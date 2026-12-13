#include <iostream>
#include <limits>
#include "ui_theme.h"
#include "scheduling.h"
#include "memory.h"
#include "deadlock.h"
#include "sync.h"

int main() {
    int choice = -1;
    while (choice != 0) {
        UI::printBootBanner();
        std::cout << "1. Cognitive Core   (CPU Scheduling)\n"
                  << "2. Memory Matrix    (Memory Allocation)\n"
                  << "3. Logic Paradox    (Deadlock / RAG)\n"
                  << "4. Neural Sync      (Thread Synchronization)\n"
                  << "0. Exit Terminal\n"
                  << "\nSelect subsystem: ";

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << UI::RED << "Invalid input. Enter a number 0-4.\n\n" << UI::RESET;
            continue;
        }

        switch (choice) {
            case 1: CpuCore::run(); break;
            case 2: MemoryCore::run(); break;
            case 3: DeadlockCore::run(); break;
            case 4: SyncCore::run(); break;
            case 0: std::cout << UI::GREEN << "Shutting down VISION.exe...\n" << UI::RESET; break;
            default: std::cout << UI::RED << "Invalid option.\n\n" << UI::RESET;
        }
    }
    return 0;
}
