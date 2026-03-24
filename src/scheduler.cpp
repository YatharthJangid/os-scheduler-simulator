#include "scheduler.hpp"
#include <numeric>
#include <iomanip>

// ---------------------------------------------------------------
// Metrics
// ---------------------------------------------------------------
void Metrics::compute(const std::vector<Process*>& done) {
    totalProcesses = static_cast<int>(done.size());
    if (totalProcesses == 0) return;

    double sumWT = 0, sumTAT = 0, sumRT = 0;
    for (auto* p : done) {
        sumWT  += p->getWaitingTime();
        sumTAT += p->getTurnAroundTime();
        sumRT  += p->getResponseTime();
    }
    avgWaitingTime    = sumWT  / totalProcesses;
    avgTurnaroundTime = sumTAT / totalProcesses;
    avgResponseTime   = sumRT  / totalProcesses;
}

void Metrics::print(const std::string& algName) const {
    std::cout << "\n--- " << algName << " Performance Metrics ---\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Processes completed : " << totalProcesses      << "\n";
    std::cout << "  Context switches    : " << contextSwitches     << "\n";
    std::cout << "  Avg Waiting Time    : " << avgWaitingTime      << " ms\n";
    std::cout << "  Avg Turnaround Time : " << avgTurnaroundTime   << " ms\n";
    std::cout << "  Avg Response Time   : " << avgResponseTime     << " ms\n";
}

// ---------------------------------------------------------------
// FCFS
// ---------------------------------------------------------------
void FCFS::addProcess(Process* p) {
    p->setState(ProcessState::READY);
    readyQueue.push(p);
}

Process* FCFS::tick(time_unit currentTime) {
    // Context-switch cooldown
    if (switchPenalty > 0) { --switchPenalty; return nullptr; }

    // If nothing running, pick next from queue
    if (current == nullptr) {
        if (readyQueue.empty()) return nullptr;
        current = readyQueue.front();
        readyQueue.pop();
        current->setState(ProcessState::RUNNING);
        if (current->getStartTime() == -1) {
            current->setStartTime(currentTime);
        }
        metrics.contextSwitches++;
        switchPenalty = CONTEXT_SWITCH_COST;
        return nullptr; // spend this tick on context switch
    }

    // Run current process for one tick
    current->decrementRemaining();

    if (current->getRemainingTime() == 0) {
        // Process finished
        current->setCompletionTime(currentTime + 1);
        current->setTurnAroundTime(current->getCompletionTime() - current->getArrivalTime());
        current->setWaitingTime(current->getTurnAroundTime() - current->getBurstTime());
        current->setResponseTime(current->getStartTime() - current->getArrivalTime());
        current->setState(ProcessState::TERMINATED);
        std::cout << "  [t=" << currentTime + 1 << "] P" << current->getPid() << " finished\n";
        Process* done = current;
        current = nullptr;
        return done;
    }
    return nullptr;
}

bool FCFS::done() const {
    return current == nullptr && readyQueue.empty();
}

// ---------------------------------------------------------------
// SJF
// ---------------------------------------------------------------
void SJF::addProcess(Process* p) {
    p->setState(ProcessState::READY);
    readyQueue.push(p);
}

Process* SJF::tick(time_unit currentTime) {
    if (switchPenalty > 0) { --switchPenalty; return nullptr; }

    if (current == nullptr) {
        if (readyQueue.empty()) return nullptr;
        current = readyQueue.top();
        readyQueue.pop();
        current->setState(ProcessState::RUNNING);
        if (current->getStartTime() == -1)
            current->setStartTime(currentTime);
        metrics.contextSwitches++;
        switchPenalty = CONTEXT_SWITCH_COST;
        return nullptr;
    }

    current->decrementRemaining();

    if (current->getRemainingTime() == 0) {
        current->setCompletionTime(currentTime + 1);
        current->setTurnAroundTime(current->getCompletionTime() - current->getArrivalTime());
        current->setWaitingTime(current->getTurnAroundTime() - current->getBurstTime());
        current->setResponseTime(current->getStartTime() - current->getArrivalTime());
        current->setState(ProcessState::TERMINATED);
        std::cout << "  [t=" << currentTime + 1 << "] P" << current->getPid() << " finished\n";
        Process* done = current;
        current = nullptr;
        return done;
    }
    return nullptr;
}

bool SJF::done() const {
    return current == nullptr && readyQueue.empty();
}

// ---------------------------------------------------------------
// Round Robin
// ---------------------------------------------------------------
void RoundRobin::addProcess(Process* p) {
    p->setState(ProcessState::READY);
    readyQueue.push(p);
}

Process* RoundRobin::tick(time_unit currentTime) {
    if (switchPenalty > 0) { --switchPenalty; return nullptr; }

    if (current == nullptr) {
        if (readyQueue.empty()) return nullptr;
        current = readyQueue.front();
        readyQueue.pop();
        current->setState(ProcessState::RUNNING);
        if (current->getStartTime() == -1)
            current->setStartTime(currentTime);
        timeInCurrent = 0;
        metrics.contextSwitches++;
        switchPenalty = CONTEXT_SWITCH_COST;
        return nullptr;
    }

    current->decrementRemaining();
    timeInCurrent++;

    if (current->getRemainingTime() == 0) {
        // Completed
        current->setCompletionTime(currentTime + 1);
        current->setTurnAroundTime(current->getCompletionTime() - current->getArrivalTime());
        current->setWaitingTime(current->getTurnAroundTime() - current->getBurstTime());
        current->setResponseTime(current->getStartTime() - current->getArrivalTime());
        current->setState(ProcessState::TERMINATED);
        std::cout << "  [t=" << currentTime + 1 << "] P" << current->getPid() << " finished\n";
        Process* done = current;
        current = nullptr;
        return done;
    }

    if (timeInCurrent >= quantum) {
        // Quantum expired — preempt
        std::cout << "  [t=" << currentTime + 1 << "] P" << current->getPid() << " preempted\n";
        current->setState(ProcessState::READY);
        readyQueue.push(current);
        current = nullptr;
        metrics.contextSwitches++;
        switchPenalty = CONTEXT_SWITCH_COST;
    }

    return nullptr;
}

bool RoundRobin::done() const {
    return current == nullptr && readyQueue.empty();
}

// ---------------------------------------------------------------
// Priority Scheduler
// ---------------------------------------------------------------
void PriorityScheduler::addProcess(Process* p) {
    p->setState(ProcessState::READY);
    readyQueue.push(p);
}

Process* PriorityScheduler::tick(time_unit currentTime) {
    if (switchPenalty > 0) { --switchPenalty; return nullptr; }

    if (current == nullptr) {
        if (readyQueue.empty()) return nullptr;
        current = readyQueue.top();
        readyQueue.pop();
        current->setState(ProcessState::RUNNING);
        if (current->getStartTime() == -1)
            current->setStartTime(currentTime);
        metrics.contextSwitches++;
        switchPenalty = CONTEXT_SWITCH_COST;
        return nullptr;
    }

    current->decrementRemaining();

    if (current->getRemainingTime() == 0) {
        current->setCompletionTime(currentTime + 1);
        current->setTurnAroundTime(current->getCompletionTime() - current->getArrivalTime());
        current->setWaitingTime(current->getTurnAroundTime() - current->getBurstTime());
        current->setResponseTime(current->getStartTime() - current->getArrivalTime());
        current->setState(ProcessState::TERMINATED);
        std::cout << "  [t=" << currentTime + 1 << "] P" << current->getPid() << " finished\n";
        Process* done = current;
        current = nullptr;
        return done;
    }
    return nullptr;
}

bool PriorityScheduler::done() const {
    return current == nullptr && readyQueue.empty();
}
