
# SOS – Memory Management Module (Person 2)

Paging-based main-memory manager for the Simple Operating System, written in C++17.

## Files

| File                  | Purpose                                                              |
| --------------------- | -------------------------------------------------------------------- |
| `MemoryManager.h`   | Constants, page table / frame table structs, `MemoryManager` class |
| `MemoryManager.cpp` | Implementation                                                       |
| `test_memory.cpp`   | Stand-alone tests + demo output (30 checks)                          |

Build and run the tests:

```
g++ -std=c++17 -Wall MemoryManager.cpp test_memory.cpp -o test_memory
./test_memory
```

## Design decisions (for the demo / write-up)

1. **Paging, 64-byte pages, 64 frames (4 KB of "RAM").** Page size is the minimum the assignment allows and keeps the frame map small enough to print. Change `PAGE_SIZE` / `NUM_FRAMES` in the header to scale it up.
2. **Physical memory is a real byte array.** Each process's script is copied into its own frames with `loadData()`, and the CPU reads it back through `translate()`. Address translation is part of every access instead of being skipped.
3. **Per-process page table + system-wide frame table**, as in Silberschatz §9.3. Every page-table entry has a frame number and a valid bit. The frame table records which pid and page own each frame.
4. **Address translation:** `page = addr / PAGE_SIZE`, `offset = addr % PAGE_SIZE`, `physical = frame * PAGE_SIZE + offset`. An address is rejected (returns `-1`) if it is negative, past the process's size or on an invalid page. That is the memory protection.
5. **Frames don't have to be contiguous.** Allocation takes the first free frames it finds, wherever they are, so there's no external fragmentation. The only waste is internal fragmentation in each process's last page, which `printSummary()` reports.
6. **Frames are zeroed on allocation**, so a new process can't read data left behind by a finished one.
7. **Not enough memory → memory-wait queue.** `allocateOrQueue()` puts the process on a FIFO wait queue when there aren't enough free frames or 10 processes are already resident. After any `deallocate()`, call `admitWaitingProcesses()`. It admits waiting processes in order and stops at the first one that still doesn't fit, so a large process can't be starved by small ones behind it.
8. **The 10-process limit** (`MAX_PROCESSES`) is enforced here. "In memory" means the process holds frames, whether it is running, in the Ready Queue or in the Disk Queue.
9. **No virtual memory or swapping** (not required). A process is either fully loaded or waiting.

## How teammates use it

```cpp
MemoryManager mm;

// Creating a process (Person 1 / process manager)
AllocStatus s = mm.allocateOrQueue(pid, scriptText.size());
if (s == AllocStatus::OK) {
    mm.loadData(pid, scriptText);          // put the program in memory
    pcb.pageTable = mm.getPageTable(pid);  // PCB holds a pointer to its page table
    readyQueue.push(pcb);                  // goes to Round Robin
} else if (s == AllocStatus::QUEUED) {
    // process waits for memory; not in Ready Queue yet
}

// CPU fetching an instruction (scheduler / CPU)
std::string line;
mm.readData(pid, pcb.programCounter, length, line);

// Process terminates
mm.deallocate(pid);
for (int newPid : mm.admitWaitingProcesses()) {
    // load its script and push its PCB to the Ready Queue
}

// Debug / demo display
mm.printMemoryMap();  mm.printPageTable(pid);  mm.printFrameTable();  mm.printSummary();
```

Note: processes in the **Disk Queue (blocked on I/O) keep their memory**. Only termination frees frames.
