#include "process.hpp"

std::string stateToString(ProcessState state) {
    switch (state) {
        case ProcessState::NEW:        return "NEW";
        case ProcessState::READY:      return "READY";
        case ProcessState::RUNNING:    return "RUNNING";
        case ProcessState::WAITING:    return "WAITING";
        case ProcessState::TERMINATED: return "TERMINATED";
        default:                       return "UNKNOWN";
    }
}

Process::Process(int pid, time_unit arrivalTime, time_unit burstTime, int priority, int numPages)
    : pid(pid), arrivalTime(arrivalTime), burstTime(burstTime),
      priority(priority), numPages(numPages), state(ProcessState::NEW),
      completionTime(-1), turnAroundTime(-1), waitingTime(-1),
      responseTime(-1), startTime(-1), remainingTime(burstTime)
{}

Process::~Process() {}

std::string Process::toString() const {
    return std::to_string(pid) + "\t" +
           std::to_string(arrivalTime) + "\t" +
           std::to_string(burstTime) + "\t" +
           std::to_string(priority) + "\t" +
           std::to_string(completionTime) + "\t" +
           std::to_string(turnAroundTime) + "\t" +
           std::to_string(waitingTime) + "\t" +
           std::to_string(responseTime);
}

std::ostream& operator<<(std::ostream& os, const Process& p) {
    return os << p.toString();
}

// --- Getters ---
int       Process::getPid()            const { return pid; }
time_unit Process::getArrivalTime()    const { return arrivalTime; }
time_unit Process::getBurstTime()      const { return burstTime; }
int       Process::getPriority()       const { return priority; }
int       Process::getNumPages()       const { return numPages; }
ProcessState Process::getState()       const { return state; }
time_unit Process::getCompletionTime() const { return completionTime; }
time_unit Process::getTurnAroundTime() const { return turnAroundTime; }
time_unit Process::getWaitingTime()    const { return waitingTime; }
time_unit Process::getResponseTime()   const { return responseTime; }
time_unit Process::getStartTime()      const { return startTime; }
time_unit Process::getRemainingTime()  const { return remainingTime; }

// --- Setters ---
void Process::setState(ProcessState s)          { state = s; }
void Process::setCompletionTime(time_unit t)    { completionTime = t; }
void Process::setTurnAroundTime(time_unit t)    { turnAroundTime = t; }
void Process::setWaitingTime(time_unit t)       { waitingTime = t; }
void Process::setResponseTime(time_unit t)      { responseTime = t; }
void Process::setStartTime(time_unit t)         { startTime = t; }
void Process::setRemainingTime(time_unit t)     { remainingTime = t; }
void Process::decrementRemaining()              { if (remainingTime > 0) remainingTime--; }
