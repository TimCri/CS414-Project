# Simple Operating System (SOS)

A console-based operating system simulation in C++.

| Setting | Value |
|---|---|
| Scheduling | Round Robin, time quantum 2 instructions |
| Memory | Paging, page size 64 bytes |
| Maximum processes | 10 |
| Ready Queue / Disk Queue | FIFO |

## Build and run
    g++ -std=c++17 -o sos main.cpp scheduler.cpp fake_parts.cpp
    ./sos

## Who owns what
| Person | Files |
|---|---|
| 1: Process management and scheduling | `scheduler.cpp` |
| 2: Memory management | `MemoryManager.h`, `MemoryManager.cpp` (to be added) |
| 3: Scripts and disk | `interpreter.cpp`, `disk.cpp` (to be added) |

`sos.h` is shared. Ask the group before changing it.
When the real parts are ready, remove `fake_parts.cpp` from the build.
