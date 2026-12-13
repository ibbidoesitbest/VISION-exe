#pragma once
#include <string>

struct Process {
    int id;
    std::string name;
    int arrivalTime;
    int burstTime;
    int priority;
    int remainingTime = 0;
    int waitingTime = 0;
    int turnaroundTime = 0;
};

struct MemoryBlock {
    int id;
    int startAddress;
    int size;
    bool isAllocated = false;
    int processId = -1;
};
