#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include "memory.h"
#include "ui_theme.h"

namespace MemoryCore {

    MemoryManager::MemoryManager() {
        initializeDefaultMemory();
    }

    void MemoryManager::initializeMemory(const std::vector<int>& blockSizes) {
        blocks.clear();
        allocations.clear();
        nextBlockId = 1;

        int currentAddress = 0;
        for (int size : blockSizes) {
            if (size <= 0) {
                continue;
            }

            MemoryBlock block;
            block.id = nextBlockId++;
            block.startAddress = currentAddress;
            block.size = size;
            block.isAllocated = false;
            block.processId = -1;

            blocks.push_back(block);
            currentAddress += size;
        }
    }

    void MemoryManager::initializeDefaultMemory() {
        // Default textbook layout: 100, 500, 200, 300, 600 units
        initializeMemory({100, 500, 200, 300, 600});
    }

    bool MemoryManager::allocateBlockAt(std::size_t index, int processId, int size) {
        if (processId <= 0 || size <= 0 || index >= blocks.size()) {
            return false;
        }
        if (blocks[index].isAllocated || blocks[index].size < size) {
            return false;
        }

        const int originalStart = blocks[index].startAddress;
        const int remaining = blocks[index].size - size;
        const int allocatedBlockId = blocks[index].id;

        // Assign the requested portion of the block to the process.
        blocks[index].size = size;
        blocks[index].isAllocated = true;
        blocks[index].processId = processId;

        // Record requested vs. allocated size (equal under exact dynamic splitting).
        AllocationRecord record;
        record.processId = processId;
        record.blockId = allocatedBlockId;
        record.requestedSize = size;
        record.allocatedSize = size;
        allocations.push_back(record);

        // Split any leftover free space into a new free block immediately after it.
        if (remaining > 0) {
            MemoryBlock leftover;
            leftover.id = nextBlockId++;
            leftover.startAddress = originalStart + size;
            leftover.size = remaining;
            leftover.isAllocated = false;
            leftover.processId = -1;

            blocks.insert(blocks.begin() + static_cast<std::ptrdiff_t>(index) + 1, leftover);
        }

        return true;
    }

    bool MemoryManager::allocateFirstFit(int processId, int size) {
        if (processId <= 0 || size <= 0) {
            return false;
        }

        for (std::size_t i = 0; i < blocks.size(); ++i) {
            if (!blocks[i].isAllocated && blocks[i].size >= size) {
                return allocateBlockAt(i, processId, size);
            }
        }

        return false;
    }

    bool MemoryManager::allocateBestFit(int processId, int size) {
        if (processId <= 0 || size <= 0) {
            return false;
        }

        bool found = false;
        std::size_t bestIndex = 0;

        for (std::size_t i = 0; i < blocks.size(); ++i) {
            if (!blocks[i].isAllocated && blocks[i].size >= size) {
                if (!found || blocks[i].size < blocks[bestIndex].size) {
                    bestIndex = i;
                    found = true;
                }
            }
        }

        if (!found) {
            return false;
        }

        return allocateBlockAt(bestIndex, processId, size);
    }

    bool MemoryManager::allocateWorstFit(int processId, int size) {
        if (processId <= 0 || size <= 0) {
            return false;
        }

        bool found = false;
        std::size_t worstIndex = 0;

        for (std::size_t i = 0; i < blocks.size(); ++i) {
            if (!blocks[i].isAllocated && blocks[i].size >= size) {
                if (!found || blocks[i].size > blocks[worstIndex].size) {
                    worstIndex = i;
                    found = true;
                }
            }
        }

        if (!found) {
            return false;
        }

        return allocateBlockAt(worstIndex, processId, size);
    }

    bool MemoryManager::deallocate(int processId) {
        if (processId <= 0) {
            return false;
        }

        bool released = false;
        for (MemoryBlock& block : blocks) {
            if (block.isAllocated && block.processId == processId) {
                block.isAllocated = false;
                block.processId = -1;
                released = true;
            }
        }

        if (!released) {
            return false;
        }

        // Remove allocation records belonging to this process.
        allocations.erase(
            std::remove_if(
                allocations.begin(),
                allocations.end(),
                [processId](const AllocationRecord& record) {
                    return record.processId == processId;
                }
            ),
            allocations.end()
        );

        // Automatically merge adjacent free blocks (previous, next, or both).
        coalesce();
        return true;
    }

    int MemoryManager::coalesce() {
        int merges = 0;
        std::size_t i = 0;

        while (i + 1 < blocks.size()) {
            if (!blocks[i].isAllocated && !blocks[i + 1].isAllocated) {
                blocks[i].size += blocks[i + 1].size;
                blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(i + 1));
                ++merges;
            } else {
                ++i;
            }
        }

        return merges;
    }

    int MemoryManager::calculateInternalFragmentation() const {
        int internalFrag = 0;
        for (const AllocationRecord& record : allocations) {
            if (record.allocatedSize > record.requestedSize) {
                internalFrag += (record.allocatedSize - record.requestedSize);
            }
        }
        return internalFrag;
    }

    int MemoryManager::calculateExternalFragmentation() const {
        int totalFree = 0;
        int largestFree = 0;

        for (const MemoryBlock& block : blocks) {
            if (!block.isAllocated) {
                totalFree += block.size;
                if (block.size > largestFree) {
                    largestFree = block.size;
                }
            }
        }

        return totalFree - largestFree;
    }

    FragmentationInfo MemoryManager::calculateFragmentation() const {
        FragmentationInfo info;

        for (const MemoryBlock& block : blocks) {
            info.totalMemory += block.size;
            if (block.isAllocated) {
                info.allocatedMemory += block.size;
            } else {
                info.freeMemory += block.size;
                if (block.size > info.largestFreeBlock) {
                    info.largestFreeBlock = block.size;
                }
            }
        }

        info.internalFragmentation = calculateInternalFragmentation();
        info.externalFragmentation = info.freeMemory - info.largestFreeBlock;
        return info;
    }

    namespace {
        // Reads a valid integer from std::cin. Returns false on EOF.
        bool readInt(const std::string& prompt, int& outValue) {
            while (true) {
                std::cout << prompt;
                if (std::cin >> outValue) {
                    return true;
                }
                if (std::cin.eof()) {
                    return false;
                }
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << UI::RED << "Invalid input. Please enter an integer.\n"
                          << UI::RESET;
            }
        }
    } // namespace

    void MemoryManager::displayFragmentationStats() const {
        const FragmentationInfo info = calculateFragmentation();

        std::cout << UI::CYAN << UI::BOLD << "\n--- Memory Statistics ---\n" << UI::RESET;
        std::cout << "Total Memory          : " << info.totalMemory << " units\n";
        std::cout << "Allocated Memory      : " << info.allocatedMemory << " units\n";
        std::cout << "Total Free Memory     : " << info.freeMemory << " units\n";
        std::cout << "Largest Free Block    : " << info.largestFreeBlock << " units\n";
        std::cout << "Internal Fragmentation: " << info.internalFragmentation
                  << " units (0 with exact dynamic splitting)\n";
        std::cout << "External Fragmentation: " << info.externalFragmentation
                  << " units (Total Free - Largest Free Block)\n\n";
    }

    void MemoryManager::displayMemoryMap() const {
        if (blocks.empty()) {
            std::cout << UI::YELLOW << "[INFO] Memory is not initialized.\n\n"
                      << UI::RESET;
            return;
        }

        std::cout << UI::CYAN << UI::BOLD << "\n=== MEMORY MAP ===\n" << UI::RESET;
        std::cout << std::left
                  << std::setw(8)  << "Block"
                  << std::setw(18) << "Address Range"
                  << std::setw(10) << "Size"
                  << std::setw(12) << "Status"
                  << "Process\n";
        std::cout << std::string(58, '-') << "\n";

        for (const MemoryBlock& block : blocks) {
            const int endAddress = block.startAddress + block.size - 1;
            const std::string range =
                "[" + std::to_string(block.startAddress) + " - " + std::to_string(endAddress) + "]";

            std::cout << std::left
                      << std::setw(8)  << ("B" + std::to_string(block.id))
                      << std::setw(18) << range
                      << std::setw(10) << block.size;

            if (block.isAllocated) {
                std::cout << UI::GREEN << std::setw(12) << "ALLOCATED" << UI::RESET
                          << "P" << block.processId << "\n";
            } else {
                std::cout << UI::YELLOW << std::setw(12) << "FREE" << UI::RESET
                          << "---\n";
            }
        }

        // Compact visual strip showing block order left-to-right.
        std::cout << "\nLayout: ";
        for (const MemoryBlock& block : blocks) {
            if (block.isAllocated) {
                std::cout << UI::GREEN << "[P" << block.processId
                          << ":" << block.size << "]" << UI::RESET;
            } else {
                std::cout << UI::YELLOW << "[FREE:" << block.size << "]" << UI::RESET;
            }
        }
        std::cout << "\n";

        displayFragmentationStats();
    }

    const std::vector<MemoryBlock>& MemoryManager::getBlocks() const {
        return blocks;
    }

    void run() {
        UI::printModuleHeader(
            "MEMORY MATRIX // MEMORY ALLOCATION",
            "Memory blocks fragmented. Ready for recovery."
        );

        MemoryManager manager;
        int choice = -1;

        while (choice != 0) {
            std::cout << UI::BOLD << "=== Memory Matrix Menu ===\n" << UI::RESET
                      << "1. Initialize Memory\n"
                      << "2. Allocate Memory (First / Best / Worst Fit)\n"
                      << "3. Deallocate Process (Auto-Coalesce)\n"
                      << "4. View Memory Map\n"
                      << "5. View Fragmentation Statistics\n"
                      << "0. Return to Main Menu\n";

            if (!readInt("\nSelect option: ", choice)) {
                std::cout << "\n";
                break;
            }

            switch (choice) {
                case 1: {
                    int initChoice = 0;
                    std::cout << "\nInitialization Mode:\n"
                              << "1. Default Layout (100, 500, 200, 300, 600)\n"
                              << "2. Single Contiguous Block (custom total size)\n"
                              << "3. Custom Block Sizes\n";

                    if (!readInt("Select mode (1-3): ", initChoice)) {
                        choice = 0;
                        break;
                    }

                    if (initChoice == 1) {
                        manager.initializeDefaultMemory();
                        std::cout << UI::GREEN
                                  << "Memory reset to default layout.\n"
                                  << UI::RESET;
                        manager.displayMemoryMap();
                    } else if (initChoice == 2) {
                        int totalSize = 0;
                        if (!readInt("Enter total memory size (> 0): ", totalSize)) {
                            choice = 0;
                            break;
                        }
                        if (totalSize <= 0) {
                            std::cout << UI::RED
                                      << "Total memory size must be positive.\n\n"
                                      << UI::RESET;
                        } else {
                            manager.initializeMemory({totalSize});
                            std::cout << UI::GREEN
                                      << "Initialized single block of " << totalSize << " units.\n"
                                      << UI::RESET;
                            manager.displayMemoryMap();
                        }
                    } else if (initChoice == 3) {
                        int count = 0;
                        if (!readInt("Enter number of blocks (> 0): ", count)) {
                            choice = 0;
                            break;
                        }
                        if (count <= 0) {
                            std::cout << UI::RED
                                      << "Block count must be positive.\n\n"
                                      << UI::RESET;
                            break;
                        }

                        std::vector<int> sizes;
                        sizes.reserve(static_cast<std::size_t>(count));
                        bool valid = true;

                        for (int i = 0; i < count; ++i) {
                            int blockSize = 0;
                            if (!readInt("Size of block " + std::to_string(i + 1) + " (> 0): ", blockSize)) {
                                choice = 0;
                                valid = false;
                                break;
                            }
                            if (blockSize <= 0) {
                                std::cout << UI::RED
                                          << "Block size must be positive. Initialization cancelled.\n\n"
                                          << UI::RESET;
                                valid = false;
                                break;
                            }
                            sizes.push_back(blockSize);
                        }

                        if (valid) {
                            manager.initializeMemory(sizes);
                            std::cout << UI::GREEN
                                      << "Initialized " << sizes.size() << " custom memory blocks.\n"
                                      << UI::RESET;
                            manager.displayMemoryMap();
                        }
                    } else {
                        std::cout << UI::RED << "Invalid initialization mode.\n\n" << UI::RESET;
                    }
                    break;
                }

                case 2: {
                    int strategy = 0;
                    std::cout << "\nAllocation Strategy:\n"
                              << "1. First Fit\n"
                              << "2. Best Fit\n"
                              << "3. Worst Fit\n";

                    if (!readInt("Select strategy (1-3): ", strategy)) {
                        choice = 0;
                        break;
                    }
                    if (strategy < 1 || strategy > 3) {
                        std::cout << UI::RED << "Invalid strategy choice.\n\n" << UI::RESET;
                        break;
                    }

                    int processId = 0;
                    int size = 0;
                    if (!readInt("Enter Process ID (> 0): ", processId) ||
                        !readInt("Enter requested size (> 0): ", size)) {
                        choice = 0;
                        break;
                    }

                    if (processId <= 0 || size <= 0) {
                        std::cout << UI::RED
                                  << "Process ID and size must be positive integers.\n\n"
                                  << UI::RESET;
                        break;
                    }

                    bool ok = false;
                    std::string strategyName;
                    if (strategy == 1) {
                        ok = manager.allocateFirstFit(processId, size);
                        strategyName = "First Fit";
                    } else if (strategy == 2) {
                        ok = manager.allocateBestFit(processId, size);
                        strategyName = "Best Fit";
                    } else {
                        ok = manager.allocateWorstFit(processId, size);
                        strategyName = "Worst Fit";
                    }

                    if (ok) {
                        std::cout << UI::GREEN
                                  << "Allocated " << size << " units to P" << processId
                                  << " using " << strategyName << ".\n"
                                  << UI::RESET;
                        manager.displayMemoryMap();
                    } else {
                        std::cout << UI::RED
                                  << "Allocation failed: no single free block can fit "
                                  << size << " units.\n\n"
                                  << UI::RESET;
                    }
                    break;
                }

                case 3: {
                    int processId = 0;
                    if (!readInt("\nEnter Process ID to deallocate (> 0): ", processId)) {
                        choice = 0;
                        break;
                    }

                    if (processId <= 0) {
                        std::cout << UI::RED
                                  << "Invalid Process ID. Must be a positive integer.\n\n"
                                  << UI::RESET;
                        break;
                    }

                    if (manager.deallocate(processId)) {
                        std::cout << UI::GREEN
                                  << "Released memory for P" << processId
                                  << " and coalesced adjacent free blocks.\n"
                                  << UI::RESET;
                        manager.displayMemoryMap();
                    } else {
                        std::cout << UI::RED
                                  << "Process P" << processId
                                  << " not found in allocated memory.\n\n"
                                  << UI::RESET;
                    }
                    break;
                }

                case 4:
                    manager.displayMemoryMap();
                    break;

                case 5:
                    manager.displayFragmentationStats();
                    break;

                case 0:
                    std::cout << UI::GREEN << "Exiting Memory Matrix...\n\n" << UI::RESET;
                    break;

                default:
                    std::cout << UI::RED << "Invalid option. Enter 0-5.\n\n" << UI::RESET;
            }
        }
    }

} // namespace MemoryCore
