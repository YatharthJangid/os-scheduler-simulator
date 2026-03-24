#ifndef SIMULATOR_HPP
#define SIMULATOR_HPP

#include "scheduler.hpp"
#include "memory_manager.hpp"
#include <vector>
#include <memory>
#include <algorithm>

class Simulator {
public:
    // Takes ownership of processes; scheduler is passed by caller
    explicit Simulator(std::vector<Process*> processes);
    ~Simulator();

    // Run the full simulation with the given scheduler.
    // Returns list of completed processes (caller must NOT delete them —
    // the simulator owns the original Process objects).
    std::vector<Process*> run(Scheduler* scheduler, const std::string& algName);

    // Utility: sort by arrival time
    void sortByArrival();

private:
    std::vector<Process*> processes; // owned here
    void resetProcesses();           // restore state for a fresh run
};

#endif // SIMULATOR_HPP
