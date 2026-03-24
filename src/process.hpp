#ifndef PROCESS_HPP
#define PROCESS_HPP

#include <iostream>
#include <string>
#include <memory>

typedef long long time_unit;

// Process lifecycle states
enum class ProcessState {
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED
};

std::string stateToString(ProcessState state);

class Process {
private:
    int pid;
    time_unit arrivalTime;
    time_unit burstTime;
    int priority;          // lower number = higher priority
    int numPages;          // number of memory pages this process needs
    ProcessState state;

    time_unit completionTime;
    time_unit turnAroundTime;
    time_unit waitingTime;
    time_unit responseTime;
    time_unit startTime;
    time_unit remainingTime; // for preemptive algorithms

public:
    Process(int pid, time_unit arrivalTime, time_unit burstTime, int priority = 0, int numPages = 4);
    ~Process();

    std::string toString() const;

    // Getters
    int getPid() const;
    time_unit getArrivalTime() const;
    time_unit getBurstTime() const;
    int getPriority() const;
    int getNumPages() const;
    ProcessState getState() const;
    time_unit getCompletionTime() const;
    time_unit getTurnAroundTime() const;
    time_unit getWaitingTime() const;
    time_unit getResponseTime() const;
    time_unit getStartTime() const;
    time_unit getRemainingTime() const;

    // Setters
    void setState(ProcessState s);
    void setCompletionTime(time_unit t);
    void setTurnAroundTime(time_unit t);
    void setWaitingTime(time_unit t);
    void setResponseTime(time_unit t);
    void setStartTime(time_unit t);
    void setRemainingTime(time_unit t);
    void decrementRemaining();

    friend std::ostream& operator<<(std::ostream& os, const Process& p);
};

#endif // PROCESS_HPP
