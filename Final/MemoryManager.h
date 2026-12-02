// MemoryManager.h
// SOS (Simple Operating System) - Person 2: Memory Management
// Paging-based main memory manager.
//
//  - Physical memory is a flat byte array split into fixed-size FRAMES.
//  - Each process has its own PAGE TABLE (page -> frame, valid bit).
//    The PCB's `pageTable` field points to it.
//  - A system-wide FRAME TABLE records which frames are free / owned by whom.
//  - Logical address = (page number, offset); physical = frame * PAGE_SIZE + offset.
//  - A process's script is copied into its frames when it is created, and
//    instructions can be fetched back through address translation.
//  - If there are not enough free frames the request is refused and the
//    scheduler refuses to create the process (see Scheduler::createProcess).
//  - No virtual memory: a process is either fully in memory or not at all.
//
// The scheduler (Person 1) only uses the two functions declared in sos.h:
//     bool allocateMemory(ProcessControlBlock& process);
//     void freeMemory(ProcessControlBlock& process);
// Everything else here is for the interpreter (Person 3) and for demos.

#ifndef SOS_MEMORY_MANAGER_H
#define SOS_MEMORY_MANAGER_H

#include "sos.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

// ---------------- Configuration ----------------
const int PAGE_SIZE   = 64;                     // bytes (assignment: 64 or larger)
const int NUM_FRAMES  = 64;                     // number of physical frames
const int MEMORY_SIZE = PAGE_SIZE * NUM_FRAMES; // 4096 bytes of "RAM"
const int FREE_FRAME  = -1;                     // frame-table marker for a free frame
// The process limit is MAXIMUM_PROCESSES from sos.h, shared with the scheduler.

// One entry of a per-process page table.
struct PageTableEntry {
    int  frameNumber = -1;    // which physical frame holds this page
    bool valid       = false; // true if the page belongs to the process
};

// Per-process page table. ProcessControlBlock::pageTable points to one of these.
struct PageTable {
    int pid = -1;
    int processSize = 0;                 // bytes the process occupies
    std::vector<PageTableEntry> entries; // index = page number
    std::vector<int> lineStart;          // logical address where each script line starts
    int numPages() const { return static_cast<int>(entries.size()); }
};

// One entry of the system-wide frame table.
struct FrameTableEntry {
    int ownerPid   = FREE_FRAME; // -1 if free
    int pageNumber = -1;         // which page of the owner lives here
};

// Result of an allocation request.
enum class AllocStatus {
    OK,                  // allocated
    NOT_ENOUGH_MEMORY,   // not enough free frames right now
    TOO_MANY_PROCESSES,  // MAXIMUM_PROCESSES already resident
    TOO_LARGE,           // needs more frames than the whole machine has
    ALREADY_ALLOCATED,   // pid already has memory
    INVALID_SIZE         // size <= 0 (e.g. empty script)
};

std::string toString(AllocStatus s);

class MemoryManager {
public:
    MemoryManager();

    // ---------- Allocation / deallocation ----------
    AllocStatus allocate(int pid, int sizeInBytes);
    bool deallocate(int pid);   // false if the pid had no memory

    // ---------- Address translation & access (the MMU) ----------
    // Returns -1 on an invalid address (memory-protection violation).
    int  translate(int pid, int logicalAddress) const;
    bool readByte (int pid, int logicalAddress, uint8_t& out) const;
    bool writeByte(int pid, int logicalAddress, uint8_t value);
    bool loadData (int pid, const std::string& data, int logicalStart = 0);
    bool readData (int pid, int logicalStart, int length, std::string& out) const;

    // ---------- Queries ----------
    PageTable*       getPageTable(int pid);
    const PageTable* getPageTable(int pid) const;
    bool hasMemory(int pid) const { return pageTables.count(pid) > 0; }
    int  freeFrameCount() const;
    int  usedFrameCount() const { return NUM_FRAMES - freeFrameCount(); }
    int  residentProcessCount() const { return static_cast<int>(pageTables.size()); }
    int  internalFragmentation() const;   // wasted bytes in each last page
    static int pagesNeeded(int sizeInBytes);

    // ---------- Display (for demos) ----------
    void printFrameTable() const;
    void printPageTable(int pid) const;
    void printMemoryMap() const;
    void printSummary() const;

private:
    std::vector<uint8_t>         physicalMemory; // the "RAM"
    std::vector<FrameTableEntry> frameTable;     // one entry per frame
    std::map<int, PageTable>     pageTables;     // pid -> page table (std::map keeps
                                                 // pointers stable for the PCBs)
};

// The single memory manager used by the whole OS.
extern MemoryManager memoryManager;

// ---------- Extra helpers for Person 3 and the console ----------
// Fetch script line `lineNumber` of a process from main memory (through the
// page table). Returns false if the line does not exist.
bool fetchInstruction(const ProcessControlBlock& process, int lineNumber, std::string& out);

// Print the memory map, frame table and summary (menu option in main.cpp).
void showMemory();

#endif // SOS_MEMORY_MANAGER_H
