#include "scheduling.h"
#include "ui_theme.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace CpuCore {

    namespace {

        int readIntInRange(const std::string& prompt, int minVal, int maxVal) {
            int value = 0;
            while (true) {
                std::cout << prompt;
                if (!(std::cin >> value)) {
                    if (std::cin.eof()) {
                        return minVal;
                    }
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << UI::RED << "Invalid input. Please enter a whole number.\n" << UI::RESET;
                    continue;
                }
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                if (value < minVal || value > maxVal) {
                    std::cout << UI::RED << "Value must be between " << minVal
                              << " and " << maxVal << ".\n" << UI::RESET;
                    continue;
                }
                return value;
            }
        }

        std::vector<Process> getPresetProcesses() {
            // Includes non-zero arrivals and an idle gap (t=7 to t=9) for clear verification.
            return {
                {1, "P1", 0,  4, 2},
                {2, "P2", 2,  3, 1},
                {3, "P3", 9,  2, 3},
                {4, "P4", 10, 5, 2},
                {5, "P5", 12, 1, 1}
            };
        }

        std::vector<Process> enterCustomProcesses() {
            const int count = readIntInRange("Enter number of processes (1-15): ", 1, 15);
            std::vector<Process> processes;
            processes.reserve(static_cast<std::size_t>(count));

            for (int i = 0; i < count; ++i) {
                Process p{};
                p.id = i + 1;
                p.name = "P" + std::to_string(p.id);
                std::cout << UI::CYAN << "\n--- Process " << p.name << " ---\n" << UI::RESET;
                p.arrivalTime = readIntInRange("  Arrival Time (>= 0): ", 0, 10000);
                p.burstTime = readIntInRange("  Burst Time   (>= 1): ", 1, 10000);
                p.priority = 0;
                processes.push_back(p);
            }
            return processes;
        }

        std::vector<Process> loadProcessesMenu() {
            std::cout << "\n" << UI::BOLD << "Process Input Source:\n" << UI::RESET
                      << "1. Load Preset Sample Set (5 processes)\n"
                      << "2. Enter Custom Processes\n";
            const int source = readIntInRange("Select input option (1-2): ", 1, 2);
            if (source == 1) {
                std::cout << UI::GREEN << "Loaded preset sample set (P1-P5).\n" << UI::RESET;
                return getPresetProcesses();
            }
            return enterCustomProcesses();
        }

    } // namespace

    ScheduleResult runFCFS(std::vector<Process> processes) {
        ScheduleResult result;
        if (processes.empty()) {
            return result;
        }

        std::stable_sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
            if (a.arrivalTime != b.arrivalTime) {
                return a.arrivalTime < b.arrivalTime;
            }
            return a.id < b.id;
        });

        int currentTime = 0;
        long long totalWT = 0;
        long long totalTAT = 0;

        for (auto& p : processes) {
            if (currentTime < p.arrivalTime) {
                result.timeline.push_back({"IDLE", currentTime, p.arrivalTime, true});
                currentTime = p.arrivalTime;
            }

            const int startTime = currentTime;
            const int completionTime = startTime + p.burstTime;

            p.turnaroundTime = completionTime - p.arrivalTime;
            p.waitingTime = p.turnaroundTime - p.burstTime;
            p.remainingTime = 0;

            totalWT += p.waitingTime;
            totalTAT += p.turnaroundTime;

            result.timeline.push_back({p.name, startTime, completionTime, false});
            currentTime = completionTime;
        }

        const auto n = static_cast<double>(processes.size());
        result.avgWaitingTime = static_cast<double>(totalWT) / n;
        result.avgTurnaroundTime = static_cast<double>(totalTAT) / n;
        result.processes = std::move(processes);
        return result;
    }

    ScheduleResult runSJF(std::vector<Process> processes) {
        ScheduleResult result;
        if (processes.empty()) {
            return result;
        }

        const std::size_t n = processes.size();
        std::vector<bool> done(n, false);
        std::size_t completedCount = 0;
        int currentTime = 0;
        long long totalWT = 0;
        long long totalTAT = 0;

        while (completedCount < n) {
            int bestIdx = -1;
            int earliestNextArrival = std::numeric_limits<int>::max();

            for (std::size_t i = 0; i < n; ++i) {
                if (done[i]) {
                    continue;
                }
                if (processes[i].arrivalTime <= currentTime) {
                    const int idx = static_cast<int>(i);
                    if (bestIdx == -1 ||
                        processes[idx].burstTime < processes[bestIdx].burstTime ||
                        (processes[idx].burstTime == processes[bestIdx].burstTime &&
                         (processes[idx].arrivalTime < processes[bestIdx].arrivalTime ||
                          (processes[idx].arrivalTime == processes[bestIdx].arrivalTime &&
                           processes[idx].id < processes[bestIdx].id)))) {
                        bestIdx = idx;
                    }
                } else {
                    earliestNextArrival = std::min(earliestNextArrival, processes[i].arrivalTime);
                }
            }

            if (bestIdx == -1) {
                result.timeline.push_back({"IDLE", currentTime, earliestNextArrival, true});
                currentTime = earliestNextArrival;
                continue;
            }

            auto& p = processes[static_cast<std::size_t>(bestIdx)];
            const int startTime = currentTime;
            const int completionTime = startTime + p.burstTime;

            p.turnaroundTime = completionTime - p.arrivalTime;
            p.waitingTime = p.turnaroundTime - p.burstTime;
            p.remainingTime = 0;

            totalWT += p.waitingTime;
            totalTAT += p.turnaroundTime;

            result.timeline.push_back({p.name, startTime, completionTime, false});
            currentTime = completionTime;
            done[static_cast<std::size_t>(bestIdx)] = true;
            ++completedCount;
        }

        const auto count = static_cast<double>(n);
        result.avgWaitingTime = static_cast<double>(totalWT) / count;
        result.avgTurnaroundTime = static_cast<double>(totalTAT) / count;
        result.processes = std::move(processes);
        return result;
    }

    void printGanttChart(const std::vector<GanttSegment>& timeline) {
        if (timeline.empty()) {
            std::cout << UI::YELLOW << "No timeline data to display.\n" << UI::RESET;
            return;
        }

        std::vector<int> widths;
        widths.reserve(timeline.size());
        for (const auto& seg : timeline) {
            const int minWidth = std::max(6, static_cast<int>(seg.label.size()) + 4);
            widths.push_back(minWidth);
        }

        auto printBorder = [&]() {
            std::cout << "+";
            for (const int w : widths) {
                std::cout << std::string(static_cast<std::size_t>(w), '-') << "+";
            }
            std::cout << "\n";
        };

        std::cout << "\n" << UI::CYAN << UI::BOLD << "=== ASCII GANTT CHART ===" << UI::RESET << "\n";
        printBorder();

        std::cout << "|";
        for (std::size_t i = 0; i < timeline.size(); ++i) {
            const auto& seg = timeline[i];
            const int w = widths[i];
            const int labelLen = static_cast<int>(seg.label.size());
            const int leftPad = (w - labelLen) / 2;
            const int rightPad = w - labelLen - leftPad;

            const std::string& color = seg.isIdle ? UI::RED : UI::GREEN;
            std::cout << std::string(static_cast<std::size_t>(leftPad), ' ')
                      << color << UI::BOLD << seg.label << UI::RESET
                      << std::string(static_cast<std::size_t>(rightPad), ' ')
                      << "|";
        }
        std::cout << "\n";

        printBorder();

        // Print timestamps aligned directly beneath each '+' junction.
        std::string currentLabel = std::to_string(timeline.front().startTime);
        std::cout << currentLabel;
        for (std::size_t i = 0; i < timeline.size(); ++i) {
            const int step = widths[i] + 1;
            const int spaces = std::max(1, step - static_cast<int>(currentLabel.size()));
            std::cout << std::string(static_cast<std::size_t>(spaces), ' ');
            currentLabel = std::to_string(timeline[i].endTime);
            std::cout << currentLabel;
        }
        std::cout << "\n\n";
    }

    void printResultsTable(const ScheduleResult& result) {
        if (result.processes.empty()) {
            return;
        }

        std::cout << UI::CYAN << UI::BOLD
                  << "=== SCHEDULING METRICS ===" << UI::RESET << "\n";
        std::cout << UI::BOLD
                  << std::left
                  << std::setw(6)  << "PID"
                  << std::setw(10) << "Process"
                  << std::setw(8)  << "AT"
                  << std::setw(8)  << "BT"
                  << std::setw(8)  << "CT"
                  << std::setw(8)  << "TAT"
                  << std::setw(8)  << "WT"
                  << UI::RESET << "\n";
        std::cout << std::string(56, '-') << "\n";

        for (const auto& p : result.processes) {
            const int completionTime = p.arrivalTime + p.turnaroundTime;
            std::cout << std::left
                      << std::setw(6)  << p.id
                      << std::setw(10) << p.name
                      << std::setw(8)  << p.arrivalTime
                      << std::setw(8)  << p.burstTime
                      << std::setw(8)  << completionTime
                      << std::setw(8)  << p.turnaroundTime
                      << std::setw(8)  << p.waitingTime
                      << "\n";
        }

        std::cout << std::string(56, '-') << "\n";
        std::cout << std::fixed << std::setprecision(2)
                  << UI::GREEN << UI::BOLD
                  << "Average Turnaround Time : " << result.avgTurnaroundTime << "\n"
                  << "Average Waiting Time    : " << result.avgWaitingTime << "\n"
                  << UI::RESET << "\n";
    }

    void run() {
        UI::printModuleHeader(
            "COGNITIVE CORE // CPU SCHEDULING",
            "Scheduler online. Select a scheduling algorithm to recover CPU execution."
        );

        int choice = -1;
        while (choice != 0) {
            std::cout << UI::CYAN << UI::BOLD << "--- Cognitive Core Sub-Menu ---\n" << UI::RESET
                      << "1. Run FCFS (First-Come, First-Served)\n"
                      << "2. Run SJF (Shortest Job First - Non-Preemptive)\n"
                      << "3. Priority Scheduling\n"
                      << "4. Round Robin\n"
                      << "0. Return to Main Terminal\n";

            choice = readIntInRange("Select algorithm (0-4): ", 0, 4);

            auto runAndDisplay = [](ScheduleResult (*scheduler)(std::vector<Process>)) {
                auto processes = loadProcessesMenu();
                const ScheduleResult result = scheduler(std::move(processes));
                printGanttChart(result.timeline);
                printResultsTable(result);
            };

            switch (choice) {
                case 1:
                    runAndDisplay(runFCFS);
                    break;
                case 2:
                    runAndDisplay(runSJF);
                    break;
                case 3:
                    std::cout << UI::YELLOW << "Priority Scheduling: Coming in Week 2.\n\n" << UI::RESET;
                    break;
                case 4:
                    std::cout << UI::YELLOW << "Round Robin: Coming in Week 2.\n\n" << UI::RESET;
                    break;
                case 0:
                    std::cout << UI::GREEN << "Returning to Main Terminal...\n\n" << UI::RESET;
                    break;
                default:
                    break;
            }
        }
    }

} // namespace CpuCore
