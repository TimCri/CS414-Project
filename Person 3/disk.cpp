#include "sos.h"
#include <iostream>

namespace {
constexpr int DISK_TICKS = 3;
struct DiskRequest {
    ProcessControlBlock* process;
    int remainingTicks;
};
std::deque<DiskRequest> diskQueue;
}

void addToDiskQueue(ProcessControlBlock* process) {
    diskQueue.push_back({process, DISK_TICKS});
    std::cout << "[disk] P" << process->processId << " queued for I/O\n";
}

void diskStep() {
    if (diskQueue.empty()) return;
    auto& request = diskQueue.front();
    --request.remainingTicks;
    std::cout << "[disk] P" << request.process->processId << ": "
              << request.remainingTicks << " tick(s) remaining\n";
    if (request.remainingTicks == 0) {
        auto* process = request.process;
        diskQueue.pop_front();
        globalScheduler->unblockProcess(process);
    }
}
