// CPU Scheduling Simulator
// Algorithms: FCFS, SJF, Round Robin, Priority (Strategy Pattern)
// Memory Management: FIFO and LRU page-replacement
// Build: cmake -B build && cmake --build build

#include <iostream>
#include <string>
#include <memory>
#include "process_creator.hpp"
#include "simulator.hpp"
#include "memory_manager.hpp"

static void printBanner() {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════╗\n";
    std::cout << "  ║     CPU Scheduling Simulator         ║\n";
    std::cout << "  ║     CS-301 Operating Systems         ║\n";
    std::cout << "  ╚══════════════════════════════════════╝\n\n";
}

static void memoryDemo(const std::vector<Process*>& processes) {
    std::cout << "\n========================================\n";
    std::cout << "  Memory Management Demo (3 frames)\n";
    std::cout << "========================================\n";

    // Simulate page accesses: each process accesses its pages in sequence
    auto runPolicy = [&](MemoryManager::Policy policy, const std::string& name) {
        MemoryManager mm(3, policy);
        for (auto* p : processes) {
            for (int pg = 0; pg < p->getNumPages(); pg++) {
                bool hit = mm.accessPage(p->getPid(), pg);
                std::cout << "  P" << p->getPid() << " page " << pg
                          << " -> " << (hit ? "HIT " : "FAULT") << "\n";
            }
            // Access first page again to test replacement logic
            mm.accessPage(p->getPid(), 0);
        }
        mm.printStats();
    };

    runPolicy(MemoryManager::Policy::FIFO, "FIFO");
    runPolicy(MemoryManager::Policy::LRU,  "LRU");
}

int main() {
    printBanner();

    int choice;
    std::cout << "Process set:\n";
    std::cout << "  1. Demo (fixed 5 processes)\n";
    std::cout << "  2. Random processes\n";
    std::cout << "Choice: ";
    std::cin >> choice;

    std::vector<Process*> processes;
    if (choice == 2) {
        int n;
        std::cout << "Number of processes: ";
        std::cin >> n;
        processes = ProcessCreator::createRandom(n);
    } else {
        processes = ProcessCreator::createDemo();
    }

    // Print initial process table
    std::cout << "\nPID\tAT\tBT\tPri\tPages\n";
    std::cout << std::string(40, '-') << "\n";
    for (auto* p : processes) {
        std::cout << p->getPid()         << "\t"
                  << p->getArrivalTime() << "\t"
                  << p->getBurstTime()   << "\t"
                  << p->getPriority()    << "\t"
                  << p->getNumPages()    << "\n";
    }

    std::cout << "\nScheduling algorithm:\n";
    std::cout << "  1. FCFS   (First Come First Serve)\n";
    std::cout << "  2. SJF    (Shortest Job First)\n";
    std::cout << "  3. RR     (Round Robin)\n";
    std::cout << "  4. Priority (non-preemptive)\n";
    std::cout << "Choice: ";
    int algChoice;
    std::cin >> algChoice;

    std::unique_ptr<Scheduler> scheduler;
    std::string algName;

    switch (algChoice) {
        case 1:
            scheduler = std::make_unique<FCFS>();
            algName   = "FCFS";
            break;
        case 2:
            scheduler = std::make_unique<SJF>();
            algName   = "SJF";
            break;
        case 3: {
            time_unit q;
            std::cout << "Time quantum: ";
            std::cin >> q;
            scheduler = std::make_unique<RoundRobin>(q);
            algName   = "Round Robin (q=" + std::to_string(q) + ")";
            break;
        }
        case 4:
            scheduler = std::make_unique<PriorityScheduler>();
            algName   = "Priority";
            break;
        default:
            std::cout << "Invalid choice.\n";
            for (auto* p : processes) delete p;
            return 1;
    }

    // NOTE: Simulator takes ownership of the process pointers
    Simulator sim(processes);
    processes.clear(); // sim owns them now

    sim.run(scheduler.get(), algName);

    // Memory management demo using a fresh demo set for illustration
    auto demoProcs = ProcessCreator::createDemo();
    memoryDemo(demoProcs);
    for (auto* p : demoProcs) delete p;

    return 0;
}
