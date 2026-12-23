#include <array>
#include <atomic>
#include <barrier>
#include <iostream>
#include <mutex>
#include <semaphore>
#include <thread>
#include <vector>
#include "sync.h"
#include "ui_theme.h"

namespace SyncCore {
    int runSharedCounterRace(int workerCount, int incrementsPerWorker) {
        // The individual accesses are safe, but read + add + write is not
        // one atomic operation, so concurrent workers can lose updates.
        std::atomic<int> sharedCounter{0};
        std::barrier<> firstUpdate(workerCount);
        std::vector<std::thread> workers;
        workers.reserve(workerCount);

        for (int i = 0; i < workerCount; ++i) {
            workers.emplace_back([&] {
                for (int n = 0; n < incrementsPerWorker; ++n) {
                    const int current = sharedCounter.load(std::memory_order_relaxed);

                    // Force the first overlapping read/write to make the
                    // race reproducible; the barrier does not guard updates.
                    if (n == 0) firstUpdate.arrive_and_wait();
                    sharedCounter.store(current + 1, std::memory_order_relaxed);
                    if (n == 0) firstUpdate.arrive_and_wait();
                }
            });
        }

        for (auto& worker : workers) {
            worker.join();
        }
        return sharedCounter.load(std::memory_order_relaxed);
    }

    int runMutexCounter(int workerCount, int incrementsPerWorker) {
        int sharedCounter = 0;
        std::mutex counterMutex;
        std::vector<std::thread> workers;

        for (int i = 0; i < workerCount; ++i) {
            workers.emplace_back([&] {
                for (int n = 0; n < incrementsPerWorker; ++n) {
                    // Only one worker can modify the counter at a time.
                    std::lock_guard<std::mutex> lock(counterMutex);
                    ++sharedCounter;
                }
            });
        }
        for (auto& worker : workers) {
            worker.join();
        }
        return sharedCounter;
    }

    int runSemaphoreCounter(int workerCount, int incrementsPerWorker) {
        int sharedCounter = 0;
        // One permit means only one worker can enter the critical section.
        std::counting_semaphore<1> permit(1);
        std::vector<std::thread> workers;

        for (int i = 0; i < workerCount; ++i) {
            workers.emplace_back([&] {
                for (int n = 0; n < incrementsPerWorker; ++n) {
                    permit.acquire();
                    ++sharedCounter;
                    permit.release();
                }
            });
        }
        for (auto& worker : workers) {
            worker.join();
        }
        return sharedCounter;
    }

    void run() {
        UI::printModuleHeader("NEURAL SYNC // THREAD SYNCHRONIZATION",
                              "Concurrent updates can corrupt the shared operation count.");

        constexpr int workerCount = 4;
        constexpr int incrementsPerWorker = 10000;
        constexpr int expectedTotal = workerCount * incrementsPerWorker;

        std::cout << UI::CYAN << "Workers: " << workerCount
                  << " | Operations per worker: " << incrementsPerWorker
                  << "\n" << UI::RESET;
        std::cout << UI::BOLD << "\n[1] BASELINE - PRIVATE COUNTERS\n" << UI::RESET;

        std::array<int, workerCount> results{};
        std::vector<std::thread> workers;
        workers.reserve(workerCount);

        // Each worker first uses its own counter as a known-good baseline.
        for (int i = 0; i < workerCount; ++i) {
            workers.emplace_back([&, i] {
                for (int n = 0; n < incrementsPerWorker; ++n) {
                    ++results[i];
                }
            });
        }

        // Wait for every worker to finish before reading its result.
        for (auto& worker : workers) {
            worker.join();
        }

        int total = 0;
        for (int i = 0; i < workerCount; ++i) {
            std::cout << UI::CYAN << "Worker " << i + 1 << ": "
                      << results[i] << " completed operations\n" << UI::RESET;
            total += results[i];
        }

        std::cout << "\nExpected operations: " << expectedTotal
                  << "\nCompleted operations: " << total << "\n";
        std::cout << (total == expectedTotal ? UI::GREEN : UI::RED)
                  << (total == expectedTotal ? "[OK] All private updates recorded.\n"
                                             : "[ERROR] Baseline count mismatch.\n")
                  << UI::RESET;

        std::cout << UI::BOLD << "\n[2] RACE CONDITION - SHARED COUNTER\n"
                  << UI::RESET;
        std::cout << "Workers read, increment and write the same counter without"
                     " protecting the complete update.\n";
        const int racedTotal = runSharedCounterRace(workerCount, incrementsPerWorker);
        const int lostUpdates = expectedTotal - racedTotal;
        std::cout << "Expected operations: " << expectedTotal
                  << "\nShared counter operations: " << racedTotal
                  << "\nLost operations: " << lostUpdates << "\n";

        if (lostUpdates > 0) {
            std::cout << UI::RED << "[ALERT] Race condition detected: overlapping "
                         "updates overwrote each other.\n" << UI::RESET;
        } else {
            std::cout << UI::YELLOW << "[INFO] No lost updates observed in this run.\n"
                      << UI::RESET;
        }
        std::cout << UI::YELLOW
                  << "Recovery: protect the complete update with synchronization.\n"
                  << UI::RESET;
    }
}
