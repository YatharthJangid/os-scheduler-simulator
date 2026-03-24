# CPU Scheduling Simulator

A C++17 simulation of classic CPU scheduling algorithms and memory-management page-replacement policies, written as part of the CS-301 Operating Systems course.

## Features

### CPU Scheduling (Strategy Pattern)
| Algorithm | Type | Description |
|---|---|---|
| **FCFS** | Non-preemptive | First Come First Serve — processes run in arrival order |
| **SJF** | Non-preemptive | Shortest Job First — shortest burst-time next |
| **Round Robin** | Preemptive | Time-sliced; configurable quantum |
| **Priority** | Non-preemptive | Lower priority number = higher precedence |

Each algorithm is a concrete strategy implementing the `Scheduler` interface (Strategy Pattern). The `Simulator` is algorithm-agnostic and drives the clock loop.

### Process Model
- **States**: `NEW → READY → RUNNING → WAITING → TERMINATED`
- Per-process fields: PID, arrival time, burst time, priority, number of pages
- Metrics computed per process: completion time (CT), turnaround time (TAT), waiting time (WT), response time (RT)
- **Context-switch overhead**: 1 time-unit penalty on every process switch

### Memory Management
Two page-replacement algorithms simulated with a configurable frame pool:
- **FIFO** — evicts the page that has been in memory the longest
- **LRU** — evicts the least-recently-used page

Stats reported: total accesses, page hits, page faults, hit rate.

## Architecture

```
┌──────────────┐       ┌───────────────────────────────────┐
│  Simulator   │──────▶│         Scheduler (abstract)       │
│  (context)   │       │  + addProcess(Process*)            │
└──────┬───────┘       │  + tick(time_unit) : Process*      │
       │               └──────────────────┬────────────────┘
       │                                  │ implements
       ▼                                  ▼
  std::vector         ┌──────────┬──────────┬──────────────┐
  <Process*>          │  FCFS    │   SJF    │  RoundRobin  │  PriorityScheduler
                      └──────────┴──────────┴──────────────┘

┌───────────────┐
│ MemoryManager │  Policy: FIFO | LRU
│ accessPage()  │
└───────────────┘
```

## Build

Requirements: CMake ≥ 3.16, a C++17 compiler (GCC 9+, Clang 10+, MSVC 19.14+), internet access for GoogleTest download.

```bash
cmake -B build
cmake --build build
```

## Run

```bash
./build/scheduler        # Linux/macOS
build\Debug\scheduler.exe  # Windows
```

You will be prompted to choose a process set and scheduling algorithm interactively.

## Run Tests

```bash
cd build
ctest --output-on-failure
# or directly:
./run_tests        # Linux/macOS
.\run_tests.exe    # Windows
```

### Test Coverage (20 tests)
- **FCFS**: single/multi-process WT, TAT, context-switch count, ordering
- **SJF**: shortest-job ordering, tie-break by arrival, WT correctness
- **Round Robin**: quantum expiry preemption, completion, context switches
- **Priority**: priority ordering, tie-break by arrival, WT correctness
- **FIFO page-replacement**: cold fault, hit after load, oldest eviction, fault count
- **LRU page-replacement**: MRU promotion on hit, LRU eviction, fault count
- **Process states**: initial state, transitions, remaining-time decrement

## Project Structure

```
.
├── CMakeLists.txt
├── README.md
├── src/
│   ├── process.hpp / process.cpp        # Process class + ProcessState enum
│   ├── scheduler.hpp / scheduler.cpp    # Abstract Scheduler + FCFS, SJF, RR, Priority
│   ├── simulator.hpp / simulator.cpp    # Simulation loop + metrics
│   ├── memory_manager.hpp / .cpp        # FIFO and LRU page-replacement
│   └── process_creator.hpp              # Factory for random / demo processes
└── tests/
    └── test_scheduling.cpp              # 20+ Google Test unit tests
```
