#include <array>
#include <atomic>
#include <barrier>
#include <iostream>
#include <thread>
#include <vector>
#include "sync.h"
#include "ui_theme.h"

namespace SyncCore {
    namespace {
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
    }
    void run() {
        UI::printModuleHeader("NEURAL SYNC // THREAD SYNCHRONIZATION",
                              "Initializing concurrent neural workers.");

        constexpr int workerCount = 4;
        constexpr int incrementsPerWorker = 10000;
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

        std::cout << "\nExpected operations: " << workerCount * incrementsPerWorker
                  << "\nCompleted operations: " << total << "\n";

        const int racedTotal = runSharedCounterRace(workerCount, incrementsPerWorker);
        std::cout << "\nShared counter operations: " << racedTotal << "\n";
    }
}
