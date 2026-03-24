#ifndef PROCESS_CREATOR_HPP
#define PROCESS_CREATOR_HPP

#include "process.hpp"
#include <vector>
#include <cstdlib>
#include <ctime>

// Creates random processes for simulation
class ProcessCreator {
public:
    // Create n processes with random arrival, burst, priority, and page counts
    static std::vector<Process*> createRandom(int n, int maxArrival = 20,
                                               int maxBurst = 20,
                                               int maxPriority = 5,
                                               int maxPages = 8) {
        static bool seeded = false;
        if (!seeded) { std::srand(static_cast<unsigned>(std::time(nullptr))); seeded = true; }

        std::vector<Process*> procs;
        for (int i = 0; i < n; i++) {
            int at   = std::rand() % (maxArrival + 1);
            int bt   = 1 + std::rand() % maxBurst;
            int pri  = std::rand() % (maxPriority + 1);
            int pg   = 1 + std::rand() % maxPages;
            procs.push_back(new Process(i + 1, at, bt, pri, pg));
        }
        return procs;
    }

    // Create a fixed, deterministic set of processes (useful for demos)
    static std::vector<Process*> createDemo() {
        // PID, arrival, burst, priority, pages
        return {
            new Process(1,  0, 10, 3, 4),
            new Process(2,  2,  5, 1, 3),
            new Process(3,  4,  8, 2, 5),
            new Process(4,  6,  3, 0, 2),
            new Process(5,  8,  6, 4, 3),
        };
    }
};

#endif // PROCESS_CREATOR_HPP
