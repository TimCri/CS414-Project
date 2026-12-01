# Person 3: Script execution and disk I/O

Build from the project root:

```sh
g++ -std=c++17 -Wall -Wextra main.cpp Scheduler.cpp MemoryManager.cpp interpreter.cpp disk.cpp ScriptLoader.cpp -o sos
./sos
```

Choose 1 and enter `scripts/program1.txt` (or program2.txt / program3.txt). Choose 3 to run all processes.

## Design
- One instruction per interpreter call; scheduler owns the two-instruction quantum and process states.
- Instructions are fetched through the memory manager using the PCB program counter, which advances before execution, including disk requests.
- Eight PCB registers retain values across context switches. SET, ADD, SUB and PRINT accept R0 through R7. Arithmetic overflow and malformed instructions terminate the process with a diagnostic.
- CPU and A through E are simulated CPU operations; DISK requests three disk ticks; END terminates. End of script also terminates.
- FIFO disk queue serves only its front request per tick. Completion calls the scheduler's unblockProcess. Blocked processes retain memory.
- Script loader strips blank lines and # comments. Scripts are case-sensitive. Loops and conditionals are not implemented.
- main.cpp is a proposed shared integration change; agree with teammates before merging. Remove fake_parts.cpp from the build.

## Expected sample results
- program1: R0 = 12 after disk I/O.
- program2: R1 = 24 after two disk requests.
- program3: R0 = 9 without disk I/O.
