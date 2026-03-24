#include "memory_manager.hpp"
#include <iomanip>

MemoryManager::MemoryManager(int numFrames, Policy policy)
    : numFrames(numFrames), policy(policy)
{}

// Returns true on hit, false on page fault
bool MemoryManager::accessPage(int pid, int pageNum) {
    int key = pid * 1000 + pageNum;

    bool hit = (pageMap.count(key) > 0);

    if (hit) {
        pageHits++;
        if (policy == Policy::LRU) {
            // Move accessed page to back (most recently used)
            fifoOrder.erase(pageMap[key]);
            fifoOrder.push_back(key);
            pageMap[key] = std::prev(fifoOrder.end());
        }
    } else {
        pageFaults++;
        // Evict if frames are full
        if ((int)fifoOrder.size() >= numFrames) {
            int evict = fifoOrder.front();
            fifoOrder.pop_front();
            pageMap.erase(evict);
        }
        // Load the new page
        fifoOrder.push_back(key);
        pageMap[key] = std::prev(fifoOrder.end());
    }

    return hit;
}

void MemoryManager::reset() {
    fifoOrder.clear();
    pageMap.clear();
    pageFaults = 0;
    pageHits   = 0;
}

void MemoryManager::printStats() const {
    std::string policyName = (policy == Policy::FIFO) ? "FIFO" : "LRU";
    std::cout << "\n--- " << policyName << " Page-Replacement Stats ---\n";
    std::cout << "  Frames         : " << numFrames        << "\n";
    std::cout << "  Total accesses : " << getTotalAccess() << "\n";
    std::cout << "  Page hits      : " << pageHits         << "\n";
    std::cout << "  Page faults    : " << pageFaults       << "\n";
    if (getTotalAccess() > 0) {
        double hitRate = (100.0 * pageHits) / getTotalAccess();
        std::cout << std::fixed << std::setprecision(1);
        std::cout << "  Hit rate       : " << hitRate << "%\n";
    }
}
