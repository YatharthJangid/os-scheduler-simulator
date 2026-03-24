#ifndef MEMORY_MANAGER_HPP
#define MEMORY_MANAGER_HPP

#include <vector>
#include <list>
#include <unordered_map>
#include <string>
#include <iostream>

// ---------------------------------------------------------------
// MemoryManager — simulates frame-based paging with pluggable
// page-replacement policies (FIFO and LRU).
// ---------------------------------------------------------------
class MemoryManager {
public:
    enum class Policy { FIFO, LRU };

    explicit MemoryManager(int numFrames, Policy policy = Policy::FIFO);

    // Access a page; returns true on hit, false on page fault
    bool accessPage(int pid, int pageNum);

    // Reset state (clear all frames)
    void reset();

    int getPageFaults()  const { return pageFaults; }
    int getPageHits()    const { return pageHits; }
    int getTotalAccess() const { return pageFaults + pageHits; }

    void printStats() const;

private:
    int    numFrames;
    Policy policy;
    int    pageFaults = 0;
    int    pageHits   = 0;

    // Each entry is encoded as (pid * 1000 + pageNum) for simplicity
    // FIFO: use a queue-style list + set
    std::list<int>                 fifoOrder;  // front = oldest
    std::unordered_map<int, std::list<int>::iterator> pageMap; // page -> iterator

    // LRU: same structure but we move on hit too
    void fifoAccess(int key);
    void lruAccess(int key);
};

#endif // MEMORY_MANAGER_HPP
