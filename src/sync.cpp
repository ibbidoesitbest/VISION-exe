#include <atomic>
#include <barrier>
#include <iostream>
#include <limits>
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

    int runPrivateCounters(int workerCount, int incrementsPerWorker) {
        std::vector<int> results(workerCount, 0);
        std::vector<std::thread> workers;

        for (int i = 0; i < workerCount; ++i) {
            workers.emplace_back([&, i] {
                for (int n = 0; n < incrementsPerWorker; ++n) {
                    ++results[i];
                }
            });
        }
        for (auto& worker : workers) {
            worker.join();
        }

        int total = 0;
        for (int result : results) {
            total += result;
        }
        return total;
    }

    namespace {
        void printResult(const char* title, int expected, int actual) {
            std::cout << UI::BOLD << "\n" << title << "\n" << UI::RESET;
            std::cout << "Expected operations: " << expected
                      << "\nCompleted operations: " << actual
                      << "\nLost operations: " << expected - actual << "\n";
            if (actual == expected) {
                std::cout << UI::GREEN << "[OK] All updates recorded.\n";
            } else {
                std::cout << UI::RED << "[ALERT] Lost updates detected.\n";
            }
            std::cout << UI::RESET;
        }
    }

    void run() {
        UI::printModuleHeader("NEURAL SYNC // THREAD SYNCHRONIZATION",
                              "Recover the shared counter by protecting its critical section.");

        constexpr int workerCount = 4;
        constexpr int incrementsPerWorker = 10000;
        constexpr int expected = workerCount * incrementsPerWorker;

        while (true) {
            std::cout << UI::CYAN << "\nWorkers: " << workerCount
                      << " | Operations per worker: " << incrementsPerWorker
                      << UI::RESET << "\n"
                      << "1. Demonstrate race condition\n"
                      << "2. Recover using mutex\n"
                      << "3. Recover using semaphore\n"
                      << "4. Compare all modes\n"
                      << "0. Return to main menu\n"
                      << "Select option: ";

            int choice;
            if (!(std::cin >> choice)) {
                if (std::cin.eof()) return;
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << UI::RED << "Invalid input. Enter 0-4.\n" << UI::RESET;
                continue;
            }

            if (choice == 0) return;
            if (choice < 1 || choice > 4) {
                std::cout << UI::RED << "Invalid option. Enter 0-4.\n" << UI::RESET;
                continue;
            }

            if (choice == 1 || choice == 4) {
                printResult("BASELINE - PRIVATE COUNTERS", expected,
                            runPrivateCounters(workerCount, incrementsPerWorker));
                std::cout << "Separate reads and writes can overwrite another worker's update.\n";
                printResult("UNPROTECTED SHARED COUNTER", expected,
                            runSharedCounterRace(workerCount, incrementsPerWorker));
            }
            if (choice == 2 || choice == 4) {
                std::cout << "The mutex locks the complete increment operation.\n";
                printResult("MUTEX RECOVERY", expected,
                            runMutexCounter(workerCount, incrementsPerWorker));
            }
            if (choice == 3 || choice == 4) {
                std::cout << "A one-permit semaphore allows one worker into the critical section.\n";
                printResult("SEMAPHORE RECOVERY", expected,
                            runSemaphoreCounter(workerCount, incrementsPerWorker));
            }
        }
    }
}
