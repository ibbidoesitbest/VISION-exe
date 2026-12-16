#pragma once

#include <string>
#include <vector>
#include "types.h"

namespace CpuCore {

    struct GanttSegment {
        std::string label;
        int startTime;
        int endTime;
        bool isIdle = false;
    };

    struct ScheduleResult {
        std::vector<Process> processes;
        std::vector<GanttSegment> timeline;
        double avgWaitingTime = 0.0;
        double avgTurnaroundTime = 0.0;
    };

    void run();

    ScheduleResult runFCFS(std::vector<Process> processes);
    ScheduleResult runSJF(std::vector<Process> processes);
    void printGanttChart(const std::vector<GanttSegment>& timeline);
    void printResultsTable(const ScheduleResult& result);

} // namespace CpuCore
