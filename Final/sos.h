// sos.h - Shared header for the Simple Operating System.
// Everyone includes this file. Agree on any change with the group first.
#pragma once
#include <deque>
#include <memory>
#include <string>
#include <vector>

const int MAXIMUM_PROCESSES = 10;
const int TIME_QUANTUM = 2;      // instructions per turn
const int REGISTER_COUNT = 8;

enum class State { New, Ready, Running, Blocked, Terminated };

// What the script interpreter tells the scheduler after one instruction.
enum class ExecutionResult { Continue, Finished, WaitingForDisk };

struct ProcessControlBlock {
    int processId = 0;
    State state = State::New;
    int programCounter = 0;                 // index of the next script line
    int registers[REGISTER_COUNT] = {0};
    void* pageTable = nullptr;              // Person 2 fills this in
    int timeUsed = 0;                       // instructions run so far
    std::vector<std::string> script;        // Person 3's script lines
};

// ---------- Person 1 (scheduler) ----------
class Scheduler {
public:
    int  createProcess(const std::vector<std::string>& script); // id, or -1 if refused
    void blockProcess(ProcessControlBlock* process);            // interpreter path
    void unblockProcess(ProcessControlBlock* process);          // Person 3 calls this
    void step();                                                // one scheduling turn
    void run();                                                 // until all finish
    void showStatus() const;                                    // console table
    int  liveProcessCount() const { return liveProcesses; }

private:
    void dispatch(ProcessControlBlock* process);
    void preempt(ProcessControlBlock* process);
    void terminateProcess(ProcessControlBlock* process);
    void runOneTurn();
    static const char* stateName(State state);

    std::unique_ptr<ProcessControlBlock> processTable[MAXIMUM_PROCESSES];
    std::deque<ProcessControlBlock*> readyQueue;
    ProcessControlBlock* runningProcess = nullptr;  // only one at a time
    int liveProcesses = 0;
    int nextProcessId = 1;
};

// Person 3 can call globalScheduler->unblockProcess(process) when the disk finishes.
extern Scheduler* globalScheduler;

// ---------- Person 2 (memory) must provide ----------
bool allocateMemory(ProcessControlBlock& process);  // false = not enough memory
void freeMemory(ProcessControlBlock& process);
void showMemory();                                  // prints memory for the menu

// ---------- Person 3 (interpreter and disk) must provide ----------
ExecutionResult executeOneInstruction(ProcessControlBlock& process);
void addToDiskQueue(ProcessControlBlock* process);  // called when a process blocks
void diskStep();                                    // one tick of disk work
