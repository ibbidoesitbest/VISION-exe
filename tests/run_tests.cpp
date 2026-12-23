#include <iostream>
#include "sync.h"

bool testSync() {
    int passed = 0;
    int failed = 0;

    // Keep assertions active even in an optimized build.
    auto check = [&](const char* name, bool condition) {
        if (condition) {
            ++passed;
            std::cout << "[PASS] " << name << "\n";
        } else {
            ++failed;
            std::cout << "[FAIL] " << name << "\n";
        }
    };

    constexpr int workers = 4;
    constexpr int operations = 10000;
    constexpr int expected = workers * operations;

    std::cout << "\nNeural Sync tests\n";
    check("Private counters total 40000",
          SyncCore::runPrivateCounters(workers, operations) == expected);

    const int raced = SyncCore::runSharedCounterRace(workers, operations);
    check("Unprotected shared counter loses updates",
          raced > 0 && raced < expected);

    check("Mutex recovers all 40000 operations",
          SyncCore::runMutexCounter(workers, operations) == expected);
    check("Semaphore recovers all 40000 operations",
          SyncCore::runSemaphoreCounter(workers, operations) == expected);

    check("A single worker has no race",
          SyncCore::runSharedCounterRace(1, 100) == 100);
    check("Two workers, one update each: race loses one update",
          SyncCore::runSharedCounterRace(2, 1) == 1);
    check("Two workers, one update each: mutex preserves both",
          SyncCore::runMutexCounter(2, 1) == 2);
    check("Two workers, one update each: semaphore preserves both",
          SyncCore::runSemaphoreCounter(2, 1) == 2);

    std::cout << "Sync summary: " << passed << " passed, "
              << failed << " failed.\n";
    return failed == 0;
}

void testScheduling() {
    std::cout << "[SKIP] Scheduling tests - planned for Week 3.\n";
}

void testMemory() {
    std::cout << "[SKIP] Memory tests - planned for Week 3.\n";
}

void testDeadlock() {
    std::cout << "[SKIP] Deadlock tests - planned for Week 3.\n";
}

int main() {
    std::cout << "VISION.exe Test Suite\n";
    const bool syncPassed = testSync();
    testScheduling();
    testMemory();
    testDeadlock();

    // Nonzero exit code tells the terminal that a real test failed.
    return syncPassed ? 0 : 1;
}
