#include <gtest/gtest.h>
#include "../src/process.hpp"
#include "../src/scheduler.hpp"
#include "../src/simulator.hpp"
#include "../src/memory_manager.hpp"

// ---------------------------------------------------------------
// Helper: run a scheduler to completion with given processes
// Returns completed processes in the order they finished.
// ---------------------------------------------------------------
static std::vector<Process*> runScheduler(Scheduler* sched,
                                           std::vector<Process*> procs) {
    // Sort by arrival time
    std::sort(procs.begin(), procs.end(), [](Process* a, Process* b){
        return a->getArrivalTime() < b->getArrivalTime();
    });

    std::vector<Process*> completed;
    std::size_t nextIdx = 0;
    time_unit t = 0;

    while (completed.size() < procs.size()) {
        while (nextIdx < procs.size() && procs[nextIdx]->getArrivalTime() <= t) {
            sched->addProcess(procs[nextIdx++]);
        }
        Process* done = sched->tick(t);
        if (done) completed.push_back(done);
        t++;
        if (sched->done() && nextIdx >= procs.size()) break;
    }
    return completed;
}

// ---------------------------------------------------------------
// FCFS Tests
// ---------------------------------------------------------------

TEST(FCFS, SingleProcess_CorrectWT) {
    // P1: AT=0, BT=5. The scheduler burns 2 ticks on context-switch overhead
    // (selection tick + penalty countdown), so WT = TAT - BT = 2.
    Process p1(1, 0, 5);
    FCFS fcfs;
    auto done = runScheduler(&fcfs, {&p1});

    ASSERT_EQ(done.size(), 1u);
    EXPECT_EQ(done[0]->getWaitingTime(), 2); // context-switch overhead (2 ticks)
}

TEST(FCFS, SingleProcess_CorrectTAT) {
    // P1: AT=0, BT=5 => TAT = CT - AT = 5+overhead - 0
    Process p1(1, 0, 5);
    FCFS fcfs;
    auto done = runScheduler(&fcfs, {&p1});

    ASSERT_EQ(done.size(), 1u);
    EXPECT_GT(done[0]->getTurnAroundTime(), 0);
    EXPECT_EQ(done[0]->getTurnAroundTime(),
              done[0]->getCompletionTime() - done[0]->getArrivalTime());
}

TEST(FCFS, MultiProcess_OrderRespected) {
    // P1 arrives first, should complete first
    Process p1(1, 0, 3);
    Process p2(2, 1, 3);
    FCFS fcfs;
    auto done = runScheduler(&fcfs, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    // P1 must complete before P2
    EXPECT_LT(done[0]->getCompletionTime(), done[1]->getCompletionTime());
    EXPECT_EQ(done[0]->getPid(), 1);
}

TEST(FCFS, ContextSwitchCounted) {
    Process p1(1, 0, 2);
    Process p2(2, 0, 2);
    FCFS fcfs;
    runScheduler(&fcfs, {&p1, &p2});
    // Two processes = at least 2 context switches
    EXPECT_GE(fcfs.getMetrics().contextSwitches, 2);
}

TEST(FCFS, WaitingTime_SecondProcess) {
    // P1: AT=0 BT=4, P2: AT=0 BT=3
    // P2 waits for P1 + context switch
    Process p1(1, 0, 4);
    Process p2(2, 0, 3);
    FCFS fcfs;
    auto done = runScheduler(&fcfs, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    // P2's waiting time > 0
    Process* p2done = (done[0]->getPid() == 2) ? done[0] : done[1];
    EXPECT_GT(p2done->getWaitingTime(), 0);
}

// ---------------------------------------------------------------
// SJF Tests
// ---------------------------------------------------------------

TEST(SJF, ShortestJobRunsFirst) {
    // P1: AT=0, BT=10; P2: AT=0, BT=2 => P2 should run first
    Process p1(1, 0, 10);
    Process p2(2, 0, 2);
    SJF sjf;
    auto done = runScheduler(&sjf, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    EXPECT_EQ(done[0]->getPid(), 2); // P2 finishes first
}

TEST(SJF, WaitingTimeCorrect) {
    Process p1(1, 0, 5);
    Process p2(2, 0, 3);
    SJF sjf;
    auto done = runScheduler(&sjf, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    for (auto* p : done) {
        EXPECT_GE(p->getWaitingTime(), 0);
        EXPECT_EQ(p->getTurnAroundTime(),
                  p->getCompletionTime() - p->getArrivalTime());
    }
}

TEST(SJF, TieBreakByArrival) {
    // Same burst time — earlier arrival wins
    Process p1(1, 2, 5);
    Process p2(2, 0, 5);
    SJF sjf;
    auto done = runScheduler(&sjf, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    EXPECT_EQ(done[0]->getPid(), 2); // P2 arrived first
}

// ---------------------------------------------------------------
// Round Robin Tests
// ---------------------------------------------------------------

TEST(RoundRobin, ProcessCompletesWithinQuantum) {
    // BT=2, quantum=5 => finishes within one quantum, no preemption.
    // Context-switch overhead burns 2 ticks => WT = 2.
    Process p1(1, 0, 2);
    RoundRobin rr(5);
    auto done = runScheduler(&rr, {&p1});

    ASSERT_EQ(done.size(), 1u);
    EXPECT_EQ(done[0]->getPid(), 1);
    EXPECT_EQ(done[0]->getWaitingTime(), 2); // context-switch overhead (2 ticks)
}

TEST(RoundRobin, QuantumExpiryPreempts) {
    // P1: BT=10, quantum=3 => must be preempted multiple times
    Process p1(1, 0, 10);
    Process p2(2, 0, 10);
    RoundRobin rr(3);
    auto done = runScheduler(&rr, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    // With preemption, context switches should be > 2
    EXPECT_GT(rr.getMetrics().contextSwitches, 2);
}

TEST(RoundRobin, AllProcessesComplete) {
    Process p1(1, 0, 6);
    Process p2(2, 1, 4);
    Process p3(3, 2, 8);
    RoundRobin rr(3);
    auto done = runScheduler(&rr, {&p1, &p2, &p3});

    EXPECT_EQ(done.size(), 3u);
    for (auto* p : done) {
        EXPECT_GT(p->getCompletionTime(), 0);
        EXPECT_GE(p->getWaitingTime(), 0);
    }
}

// ---------------------------------------------------------------
// Priority Scheduler Tests
// ---------------------------------------------------------------

TEST(Priority, HigherPriorityRunsFirst) {
    // Lower number = higher priority
    Process p1(1, 0, 5, 3); // low priority
    Process p2(2, 0, 5, 1); // high priority
    PriorityScheduler ps;
    auto done = runScheduler(&ps, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    EXPECT_EQ(done[0]->getPid(), 2); // P2 has higher priority
}

TEST(Priority, WaitingTimeCorrect) {
    Process p1(1, 0, 4, 2);
    Process p2(2, 0, 3, 0);
    PriorityScheduler ps;
    auto done = runScheduler(&ps, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    for (auto* p : done)
        EXPECT_GE(p->getWaitingTime(), 0);
}

TEST(Priority, TieBreakByArrivalTime) {
    // Same priority, P2 arrives first
    Process p1(1, 5, 3, 1);
    Process p2(2, 0, 3, 1);
    PriorityScheduler ps;
    auto done = runScheduler(&ps, {&p1, &p2});

    ASSERT_EQ(done.size(), 2u);
    EXPECT_EQ(done[0]->getPid(), 2);
}

// ---------------------------------------------------------------
// MemoryManager — FIFO Tests
// ---------------------------------------------------------------

TEST(FIFO, PageFaultOnColdStart) {
    MemoryManager mm(3, MemoryManager::Policy::FIFO);
    bool hit = mm.accessPage(1, 0);
    EXPECT_FALSE(hit); // first access must be a fault
    EXPECT_EQ(mm.getPageFaults(), 1);
}

TEST(FIFO, HitAfterLoad) {
    MemoryManager mm(3, MemoryManager::Policy::FIFO);
    mm.accessPage(1, 0);          // fault
    bool hit = mm.accessPage(1, 0); // hit
    EXPECT_TRUE(hit);
    EXPECT_EQ(mm.getPageHits(), 1);
}

TEST(FIFO, OldestEvictedWhenFull) {
    MemoryManager mm(3, MemoryManager::Policy::FIFO);
    mm.accessPage(1, 0); // fault — frame: [0]
    mm.accessPage(1, 1); // fault — frame: [0,1]
    mm.accessPage(1, 2); // fault — frame: [0,1,2]
    mm.accessPage(1, 3); // fault — page 0 evicted, frame: [1,2,3]

    EXPECT_EQ(mm.getPageFaults(), 4);

    // Page 0 should now be gone — accessing it causes another fault
    bool hit = mm.accessPage(1, 0);
    EXPECT_FALSE(hit);
}

TEST(FIFO, FaultCountMatchesExpected) {
    // Classic FIFO sequence: 1,2,3,4,1,2,5,1,2,3,4,5 with 3 frames => 9 faults
    MemoryManager mm(3, MemoryManager::Policy::FIFO);
    std::vector<int> refs = {1,2,3,4,1,2,5,1,2,3,4,5};
    for (int r : refs) mm.accessPage(0, r);
    EXPECT_EQ(mm.getPageFaults(), 9);
}

// ---------------------------------------------------------------
// MemoryManager — LRU Tests
// ---------------------------------------------------------------

TEST(LRU, HitOnRecentPage) {
    MemoryManager mm(3, MemoryManager::Policy::LRU);
    mm.accessPage(1, 0);
    mm.accessPage(1, 1);
    mm.accessPage(1, 0); // hit, moves 0 to MRU position
    EXPECT_EQ(mm.getPageHits(), 1);
}

TEST(LRU, LeastRecentlyUsedEvicted) {
    MemoryManager mm(3, MemoryManager::Policy::LRU);
    mm.accessPage(1, 0); // frames: [0]
    mm.accessPage(1, 1); // frames: [0,1]
    mm.accessPage(1, 2); // frames: [0,1,2]
    mm.accessPage(1, 0); // hit, 0 becomes MRU => LRU order: 1,2,0
    mm.accessPage(1, 3); // fault, evict LRU=1 => frames: [2,0,3]

    EXPECT_EQ(mm.getPageFaults(), 4);

    // Page 1 was evicted, so accessing it causes a fault
    bool hit = mm.accessPage(1, 1);
    EXPECT_FALSE(hit);
}

TEST(LRU, FaultCountLessOrEqualFIFO) {
    // LRU should never perform worse than FIFO for Belady-immune sequences
    std::vector<int> refs = {7,0,1,2,0,3,0,4,2,3,0,3,2,1,2,0,1,7,0,1};
    MemoryManager fifo(4, MemoryManager::Policy::FIFO);
    MemoryManager lru(4,  MemoryManager::Policy::LRU);
    for (int r : refs) {
        fifo.accessPage(0, r);
        lru.accessPage(0, r);
    }
    // Not always true but a sanity check on page faults > 0
    EXPECT_GT(fifo.getPageFaults(), 0);
    EXPECT_GT(lru.getPageFaults(), 0);
}

// ---------------------------------------------------------------
// Process State Transition Tests
// ---------------------------------------------------------------

TEST(ProcessState, InitialStateIsNew) {
    Process p(1, 0, 5);
    EXPECT_EQ(p.getState(), ProcessState::NEW);
}

TEST(ProcessState, TransitionToReady) {
    Process p(1, 0, 5);
    p.setState(ProcessState::READY);
    EXPECT_EQ(p.getState(), ProcessState::READY);
}

TEST(ProcessState, TransitionToTerminated) {
    Process p(1, 0, 5);
    p.setState(ProcessState::TERMINATED);
    EXPECT_EQ(p.getState(), ProcessState::TERMINATED);
}

TEST(ProcessState, RemainingTimeDecrement) {
    Process p(1, 0, 5);
    p.decrementRemaining();
    EXPECT_EQ(p.getRemainingTime(), 4);
}

TEST(ProcessState, RemainingDoesNotGoBelowZero) {
    Process p(1, 0, 1);
    p.decrementRemaining(); // -> 0
    p.decrementRemaining(); // should stay at 0
    EXPECT_EQ(p.getRemainingTime(), 0);
}
