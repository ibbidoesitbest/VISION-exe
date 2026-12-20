#pragma once
#include <cstddef>
#include <vector>
#include "types.h"

namespace MemoryCore {

    // Tracks the requested size of an allocation without modifying MemoryBlock in types.h.
    struct AllocationRecord {
        int processId = -1;
        int blockId = -1;
        int requestedSize = 0;
        int allocatedSize = 0;
    };

    // Summary of memory usage and fragmentation metrics.
    struct FragmentationInfo {
        int totalMemory = 0;
        int allocatedMemory = 0;
        int freeMemory = 0;
        int largestFreeBlock = 0;
        int internalFragmentation = 0;
        int externalFragmentation = 0;
    };

    // Manages memory blocks and all Week 1 Memory Matrix operations.
    class MemoryManager {
    private:
        std::vector<MemoryBlock> blocks;
        std::vector<AllocationRecord> allocations;
        int nextBlockId = 1;

        // Assigns a free block at `index` to `processId` and splits leftover space.
        bool allocateBlockAt(std::size_t index, int processId, int size);

    public:
        MemoryManager();

        // Memory initialization
        void initializeMemory(const std::vector<int>& blockSizes);
        void initializeDefaultMemory();

        // Allocation strategies
        bool allocateFirstFit(int processId, int size);
        bool allocateBestFit(int processId, int size);
        bool allocateWorstFit(int processId, int size);

        // Deallocation and automatic coalescing
        bool deallocate(int processId);
        int coalesce();

        // Fragmentation calculations
        int calculateInternalFragmentation() const;
        int calculateExternalFragmentation() const;
        FragmentationInfo calculateFragmentation() const;

        // Visualization
        void displayMemoryMap() const;
        void displayFragmentationStats() const;

        // Read-only access to the current memory blocks
        const std::vector<MemoryBlock>& getBlocks() const;
    };

    void run();

} // namespace MemoryCore
