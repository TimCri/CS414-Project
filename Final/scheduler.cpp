// scheduler.cpp - Person 1: process management and Round Robin scheduling.
#include "sos.h"
#include <algorithm>
#include <iostream>

const char* Scheduler::stateName(State state) {
    switch (state) {
        case State::New:        return "New";
        case State::Ready:      return "Ready";
        case State::Running:    return "Running";
        case State::Blocked:    return "Blocked";
        case State::Terminated: return "Terminated";
    }
    return "?";
}

// Step 1: create a process. Refuse if full or if memory fails.
int Scheduler::createProcess(const std::vector<std::string>& script) {
    if (liveProcesses >= MAXIMUM_PROCESSES) {
        std::cout << "[create] refused: " << MAXIMUM_PROCESSES
                  << " processes already in memory\n";
        return -1;
    }
    int slot = -1;
    for (int i = 0; i < MAXIMUM_PROCESSES; i++) {
        if (!processTable[i]) { slot = i; break; }
    }

    auto process = std::make_unique<ProcessControlBlock>();
    process->processId = nextProcessId;
    process->state = State::New;
    process->script = script;

    if (!allocateMemory(*process)) {
        std::cout << "[create] refused: not enough memory\n";
        return -1;                       // slot and id stay unused
    }

    nextProcessId++;
    process->state = State::Ready;
    readyQueue.push_back(process.get());
    int id = process->processId;
    processTable[slot] = std::move(process);
    liveProcesses++;
    std::cout << "[create] process " << id << " is Ready\n";
    return id;
}

// Step 2: terminate. Free memory, leave all queues, free the slot.
void Scheduler::terminateProcess(ProcessControlBlock* process) {
    process->state = State::Terminated;
    std::cout << "[terminate] process " << process->processId << " finished\n";
    freeMemory(*process);
    readyQueue.erase(std::remove(readyQueue.begin(), readyQueue.end(), process),
                     readyQueue.end());
    if (runningProcess == process) runningProcess = nullptr;
    for (auto& slot : processTable) {
        if (slot.get() == process) { slot.reset(); break; }
    }
    liveProcesses--;
}

// Step 3: context switch in. Only one process may be Running.
// Registers and program counter already live inside the Process Control
// Block, so "loading" them means the interpreter reads them from it.
void Scheduler::dispatch(ProcessControlBlock* process) {
    runningProcess = process;
    process->state = State::Running;
    std::cout << "[switch] process " << process->processId
              << " Ready -> Running (pc=" << process->programCounter << ")\n";
}

// Context switch out because the time quantum ended.
void Scheduler::preempt(ProcessControlBlock* process) {
    process->state = State::Ready;
    runningProcess = nullptr;
    readyQueue.push_back(process);
    std::cout << "[switch] process " << process->processId
              << " Running -> Ready (quantum over)\n";
}

void Scheduler::blockProcess(ProcessControlBlock* process) {
    process->state = State::Blocked;
    if (runningProcess == process) runningProcess = nullptr;
    addToDiskQueue(process);
    std::cout << "[switch] process " << process->processId
              << " Running -> Blocked (waiting for disk)\n";
}

void Scheduler::unblockProcess(ProcessControlBlock* process) {
    process->state = State::Ready;
    readyQueue.push_back(process);
    std::cout << "[disk] process " << process->processId
              << " Blocked -> Ready\n";
}

// Step 4: one turn of Round Robin.
void Scheduler::runOneTurn() {
    ProcessControlBlock* process = readyQueue.front();
    readyQueue.pop_front();
    dispatch(process);

    for (int i = 0; i < TIME_QUANTUM; i++) {
        ExecutionResult result = executeOneInstruction(*process);
        process->timeUsed++;
        diskStep();                      // let the disk make progress

        if (result == ExecutionResult::Finished) {
            terminateProcess(process);
            return;
        }
        if (result == ExecutionResult::WaitingForDisk) {
            blockProcess(process);
            return;
        }
    }
    preempt(process);
}

// One scheduling step. If everyone is blocked, the disk gets a tick.
void Scheduler::step() {
    if (liveProcesses == 0) return;
    if (readyQueue.empty()) {
        std::cout << "[cpu] idle: all processes are waiting for disk\n";
        diskStep();
        return;
    }
    runOneTurn();
}

// Step 5: main loop. Runs until every process has finished.
void Scheduler::run() {
    while (liveProcesses > 0) step();
    std::cout << "[scheduler] all processes finished\n";
}

// Prints every process in memory and the Ready Queue order.
void Scheduler::showStatus() const {
    std::cout << "\nPID  STATE       PC  INSTRUCTIONS RUN\n";
    for (const auto& slot : processTable) {
        if (!slot) continue;
        std::cout << slot->processId << "\t" << stateName(slot->state) << "\t"
                  << slot->programCounter << "\t" << slot->timeUsed << "\n";
    }
    std::cout << "Processes in memory: " << liveProcesses << "/"
              << MAXIMUM_PROCESSES << "\n";
    std::cout << "Running: ";
    if (runningProcess) std::cout << runningProcess->processId;
    else std::cout << "none";
    std::cout << "\nReady Queue (front to back): ";
    for (auto* p : readyQueue) std::cout << p->processId << " ";
    std::cout << "\n\n";
}
