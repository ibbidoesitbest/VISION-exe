#include <array>
#include <iostream>
#include <thread>
#include <vector>
#include "sync.h"
#include "ui_theme.h"

namespace SyncCore {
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
    }
}
