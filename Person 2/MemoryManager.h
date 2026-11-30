// MemoryManager.h
// SOS (Simple Operating System) - Person 2: Memory Management
// Paging-based main memory manager.
//
//  - Physical memory is a flat byte array split into fixed-size FRAMES.
//  - Each process has its own PAGE TABLE (page -> frame, valid bit).
//  - A system-wide FRAME TABLE records which frames are free / owned by whom.
//  - Logical address = (page number, offset); physical = frame * PAGE_SIZE + offset.
//  - If there are not enough free frames, the process is put on a
//    memory-wait (job) queue and admitted later when memory is freed.
//  - No virtual memory: a process is either fully in memory or not at all.

#ifndef SOS_MEMORY_MANAGER_H
#define SOS_MEMORY_MANAGER_H

#include <cstdint>
#include <deque>
#include <map>
#include <string>
#include <vector>

// ---------------- Configuration ----------------
const int PAGE_SIZE      = 64;                    // bytes (assignment: 64 or larger)
const int NUM_FRAMES     = 64;                    // number of physical frames
const int MEMORY_SIZE    = PAGE_SIZE * NUM_FRAMES; // 4096 bytes of "RAM"
const int MAX_PROCESSES  = 10;                    // max processes resident in memory
const int FREE_FRAME     = -1;                    // frame-table marker for a free frame

// One entry of a per-process page table.
struct PageTableEntry {
    int  frameNumber = -1;   // which physical frame holds this page
    bool valid       = false; // true if the page belongs to the process and is in memory
};

// Per-process page table (the PCB stores a pointer to this, as in the textbook).
struct PageTable {
    int pid = -1;
    int processSize = 0;                 // bytes requested by the process
    std::vector<PageTableEntry> entries; // index = page number
    int numPages() const { return static_cast<int>(entries.size()); }
};

// One entry of the system-wide frame table.
struct FrameTableEntry {
    int ownerPid   = FREE_FRAME; // -1 if free
    int pageNumber = -1;         // which page of the owner lives here
};

// Result of an allocation request.
enum class AllocStatus {
    OK,                  // allocated, process can go to the Ready Queue
    QUEUED,              // not enough memory right now; placed on the memory-wait queue
    NOT_ENOUGH_MEMORY,   // not enough memory (when queueing is not requested)
    TOO_MANY_PROCESSES,  // already 10 processes resident
    TOO_LARGE,           // process needs more frames than the whole machine has
    ALREADY_ALLOCATED,   // pid already has memory
    INVALID_SIZE         // size <= 0
};

std::string toString(AllocStatus s);

class MemoryManager {
public:
    MemoryManager();

    // ---------- Allocation / deallocation ----------
    // Allocate enough frames for `sizeInBytes`. Does NOT queue on failure.
    AllocStatus allocate(int pid, int sizeInBytes);

    // Same as allocate(), but if memory/process slots are full the request is
    // placed on the memory-wait queue and QUEUED is returned.
    AllocStatus allocateOrQueue(int pid, int sizeInBytes);

    // Free every frame owned by `pid` and delete its page table.
    // Returns false if the pid had no memory.
    bool deallocate(int pid);

    // After a deallocate(), try to admit waiting processes (FIFO order).
    // Returns the pids that were admitted, so the scheduler can put them
    // on the Ready Queue.
    std::vector<int> admitWaitingProcesses();

    // ---------- Address translation & access ----------
    // Translate a logical address of `pid` to a physical address.
    // Returns -1 on an invalid address (memory-protection violation).
    int translate(int pid, int logicalAddress) const;

    bool readByte (int pid, int logicalAddress, uint8_t& out) const;
    bool writeByte(int pid, int logicalAddress, uint8_t value);

    // Copy a whole block (e.g. the process's script text) into its logical space.
    bool loadData(int pid, const std::string& data, int logicalStart = 0);
    // Read back `length` bytes as a string (useful for fetching script lines).
    bool readData(int pid, int logicalStart, int length, std::string& out) const;

    // ---------- Queries ----------
    const PageTable* getPageTable(int pid) const;  // pointer to store in the PCB
    bool  hasMemory(int pid) const;
    int   freeFrameCount() const;
    int   usedFrameCount() const { return NUM_FRAMES - freeFrameCount(); }
    int   residentProcessCount() const { return static_cast<int>(pageTables.size()); }
    int   waitingCount() const { return static_cast<int>(waitQueue.size()); }
    static int pagesNeeded(int sizeInBytes);

    // Internal fragmentation (wasted bytes in last page of each process).
    int   internalFragmentation() const;

    // ---------- Display (for demos) ----------
    void printFrameTable() const;
    void printPageTable(int pid) const;
    void printMemoryMap() const;   // compact one-line-per-row frame map
    void printSummary() const;

private:
    std::vector<uint8_t>         physicalMemory; // the "RAM"
    std::vector<FrameTableEntry> frameTable;     // one entry per frame
    std::map<int, PageTable>     pageTables;     // pid -> page table
    std::deque<std::pair<int,int>> waitQueue;    // (pid, size) waiting for memory

    bool isQueued(int pid) const;
};

#endif // SOS_MEMORY_MANAGER_H