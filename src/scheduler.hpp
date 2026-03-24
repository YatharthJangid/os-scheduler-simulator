#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

#include "process.hpp"
#include <vector>
#include <queue>
#include <functional>
#include <memory>
#include <iostream>

// ---------------------------------------------------------------
// Per-algorithm performance metrics
// ---------------------------------------------------------------
struct Metrics {
    double avgWaitingTime    = 0.0;
    double avgTurnaroundTime = 0.0;
    double avgResponseTime   = 0.0;
    int    contextSwitches   = 0;
    int    totalProcesses    = 0;

    void compute(const std::vector<Process*>& done);
    void print(const std::string& algName) const;
};

// ---------------------------------------------------------------
// Abstract Strategy base class
// ---------------------------------------------------------------
class Scheduler {
public:
    virtual ~Scheduler() = default;

    // Add a newly arrived process to the ready queue
    virtual void addProcess(Process* p) = 0;

    // Run one scheduling step; returns a completed process or nullptr
    virtual Process* tick(time_unit currentTime) = 0;

    // Return true when no more work to do
    virtual bool done() const = 0;

    // Access accumulated metrics
    const Metrics& getMetrics() const { return metrics; }

protected:
    Metrics    metrics;
    const int  CONTEXT_SWITCH_COST = 1; // time units added per context switch
};

// ---------------------------------------------------------------
// FCFS — First Come First Serve (non-preemptive)
// ---------------------------------------------------------------
class FCFS : public Scheduler {
public:
    void    addProcess(Process* p)         override;
    Process* tick(time_unit currentTime)   override;
    bool    done() const                   override;

private:
    std::queue<Process*> readyQueue;
    Process*   current        = nullptr;
    time_unit  switchPenalty  = 0; // countdown for context switch overhead
};

// ---------------------------------------------------------------
// SJF — Shortest Job First (non-preemptive)
// ---------------------------------------------------------------
class SJF : public Scheduler {
public:
    void    addProcess(Process* p)         override;
    Process* tick(time_unit currentTime)   override;
    bool    done() const                   override;

private:
    // min-heap by burst time, tie-break by arrival time
    struct Cmp {
        bool operator()(Process* a, Process* b) const {
            if (a->getBurstTime() != b->getBurstTime())
                return a->getBurstTime() > b->getBurstTime();
            return a->getArrivalTime() > b->getArrivalTime();
        }
    };
    std::priority_queue<Process*, std::vector<Process*>, Cmp> readyQueue;
    Process*   current       = nullptr;
    time_unit  switchPenalty = 0;
};

// ---------------------------------------------------------------
// Round Robin (preemptive, configurable quantum)
// ---------------------------------------------------------------
class RoundRobin : public Scheduler {
public:
    explicit RoundRobin(time_unit quantum = 4) : quantum(quantum) {}

    void    addProcess(Process* p)         override;
    Process* tick(time_unit currentTime)   override;
    bool    done() const                   override;

private:
    std::queue<Process*> readyQueue;
    Process*   current        = nullptr;
    time_unit  quantum;
    time_unit  timeInCurrent  = 0;
    time_unit  switchPenalty  = 0;
};

// ---------------------------------------------------------------
// Priority Scheduler (non-preemptive, lower number = higher priority)
// ---------------------------------------------------------------
class PriorityScheduler : public Scheduler {
public:
    void    addProcess(Process* p)         override;
    Process* tick(time_unit currentTime)   override;
    bool    done() const                   override;

private:
    struct Cmp {
        bool operator()(Process* a, Process* b) const {
            if (a->getPriority() != b->getPriority())
                return a->getPriority() > b->getPriority();
            return a->getArrivalTime() > b->getArrivalTime();
        }
    };
    std::priority_queue<Process*, std::vector<Process*>, Cmp> readyQueue;
    Process*   current       = nullptr;
    time_unit  switchPenalty = 0;
};

#endif // SCHEDULER_HPP
