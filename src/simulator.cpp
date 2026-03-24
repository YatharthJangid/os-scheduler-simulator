#include "simulator.hpp"
#include <iostream>
#include <iomanip>

Simulator::Simulator(std::vector<Process*> procs) : processes(std::move(procs)) {
    sortByArrival();
}

Simulator::~Simulator() {
    for (auto* p : processes) delete p;
}

void Simulator::sortByArrival() {
    std::sort(processes.begin(), processes.end(), [](Process* a, Process* b) {
        return a->getArrivalTime() < b->getArrivalTime();
    });
}

// Restore processes to their initial state for a fresh simulation run
void Simulator::resetProcesses() {
    for (auto* p : processes) {
        p->setState(ProcessState::NEW);
        p->setRemainingTime(p->getBurstTime());
        p->setCompletionTime(-1);
        p->setTurnAroundTime(-1);
        p->setWaitingTime(-1);
        p->setResponseTime(-1);
        p->setStartTime(-1);
    }
}

std::vector<Process*> Simulator::run(Scheduler* scheduler, const std::string& algName) {
    resetProcesses();

    std::cout << "\n========================================\n";
    std::cout << "  Running: " << algName << "\n";
    std::cout << "========================================\n";

    std::vector<Process*> completed;
    std::size_t nextIdx = 0;   // index into sorted processes[] for arrivals
    time_unit t = 0;

    // Run until all processes are done
    while (completed.size() < processes.size()) {
        // Admit newly arrived processes to the scheduler
        while (nextIdx < processes.size() && processes[nextIdx]->getArrivalTime() <= t) {
            std::cout << "  [t=" << t << "] P" << processes[nextIdx]->getPid() << " arrived\n";
            scheduler->addProcess(processes[nextIdx]);
            nextIdx++;
        }

        // Tick the scheduler
        Process* done = scheduler->tick(t);
        if (done != nullptr) {
            completed.push_back(done);
        }

        t++;

        // Safety valve: if scheduler is empty and no more arrivals, break
        if (scheduler->done() && nextIdx >= processes.size()) break;
    }

    // Print results table
    std::cout << "\nPID\tAT\tBT\tPri\tCT\tTAT\tWT\tRT\n";
    std::cout << std::string(64, '-') << "\n";
    for (auto* p : completed) {
        std::cout << p->getPid()          << "\t"
                  << p->getArrivalTime()  << "\t"
                  << p->getBurstTime()    << "\t"
                  << p->getPriority()     << "\t"
                  << p->getCompletionTime() << "\t"
                  << p->getTurnAroundTime() << "\t"
                  << p->getWaitingTime()    << "\t"
                  << p->getResponseTime()   << "\n";
    }

    // Compute and print metrics
    Metrics m = scheduler->getMetrics();
    m.compute(completed);
    m.print(algName);

    return completed;
}
