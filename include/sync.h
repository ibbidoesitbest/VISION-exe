#pragma once

namespace SyncCore {
    // All counter demonstrations take positive worker and operation counts.
    int runPrivateCounters(int workerCount, int incrementsPerWorker);
    int runSharedCounterRace(int workerCount, int incrementsPerWorker);
    int runMutexCounter(int workerCount, int incrementsPerWorker);
    int runSemaphoreCounter(int workerCount, int incrementsPerWorker);
    void run();
}
