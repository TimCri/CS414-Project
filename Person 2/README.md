
# SOS – Memory Management Module (Person 2)

Paging-based main-memory manager for the Simple Operating System, written in C++17.

## Files

| File                | Purpose                                                                 |
| ------------------- | ----------------------------------------------------------------------- |
| `MemoryManager.h`   | Constants, page table / frame table structs, `MemoryManager` class      |
| `MemoryManager.cpp` | Implementation, plus `allocateMemory()` / `freeMemory()` from `sos.h`   |

Build the whole OS (once Person 3's file exists):

```
g++ -std=c++17 -Wall main.cpp Scheduler.cpp MemoryManager.cpp <person3>.cpp -o sos
```

## How it connects to the scheduler (Person 1)

The scheduler only calls the two functions declared in `sos.h`:

| Call                                | When                                   | What memory does                                                                                     |
| ----------------------------------- | -------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| `allocateMemory(pcb)`               | `Scheduler::createProcess`             | Joins `pcb.script` lines with `\n`, allocates enough pages, copies the script into its frames, sets `pcb.pageTable`. Returns `false` if it doesn't fit. |
| `freeMemory(pcb)`                   | `Scheduler::terminateProcess`          | Frees every frame of the process, deletes its page table, sets `pcb.pageTable = nullptr`.              |

`pcb.pageTable` is a `void*` in `sos.h`. It points to the process's `PageTable` (cast with `static_cast<PageTable*>` if needed).

Extra helpers:

* `fetchInstruction(pcb, lineNumber, out)` lets Person 3's interpreter read a script line **from main memory, through the page table**, instead of from `pcb.script`. Returns `false` if the line doesn't exist.
* `showMemory()` prints the memory map, frame table and summary. It is option **5** in the `main.cpp` menu.

## Design decisions

1. **Paging, 64-byte pages, 64 frames (4 KB of "RAM").** 64 bytes is the minimum page size the assignment allows, and 64 frames keep the frame map small enough to print. Change `PAGE_SIZE` / `NUM_FRAMES` in the header to scale it up.
2. **Physical memory is a real byte array.** Each script is copied into the process's frames, and every read goes through `translate()`.
3. **Per-process page table + system-wide frame table**, as in Silberschatz §9.3. Every page-table entry has a frame number and a valid bit. The frame table records which pid and page own each frame.
4. **Address translation:** `page = addr / PAGE_SIZE`, `offset = addr % PAGE_SIZE`, `physical = frame * PAGE_SIZE + offset`. An address that is negative or past the process's size is rejected (returns `-1`). This is the memory protection.
5. **Frames don't have to be contiguous.** Allocation takes the first free frames anywhere in memory, so there is no external fragmentation. The only waste is internal fragmentation in each process's last page, which `printSummary()` reports.
6. **Frames are zeroed on allocation**, so a new process can't read data left behind by a finished one.
7. **Not enough memory → the process is refused.** If there aren't enough free frames (or `MAXIMUM_PROCESSES` are already resident), `allocateMemory` prints why and returns `false`. The scheduler then refuses to create the process, and no PID or table slot is used up. The user can create it again after another process finishes.
8. **The 10-process limit** uses `MAXIMUM_PROCESSES` from `sos.h`, the same constant the scheduler uses. "In memory" means running, in the Ready Queue, or in the Disk Queue.
9. **Blocked processes keep their memory.** Only termination frees frames.
10. **No virtual memory or swapping** (not required). A process is either fully loaded or not created.
