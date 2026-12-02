// MemoryManager.cpp
// SOS - Person 2: Memory Management (paging)

#include "MemoryManager.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

MemoryManager memoryManager;

std::string toString(AllocStatus s) {
    switch (s) {
        case AllocStatus::OK:                 return "OK";
        case AllocStatus::NOT_ENOUGH_MEMORY:  return "not enough free frames";
        case AllocStatus::TOO_MANY_PROCESSES: return "too many processes in memory";
        case AllocStatus::TOO_LARGE:          return "bigger than physical memory";
        case AllocStatus::ALREADY_ALLOCATED:  return "process already has memory";
        case AllocStatus::INVALID_SIZE:       return "empty program";
    }
    return "unknown";
}

MemoryManager::MemoryManager()
    : physicalMemory(MEMORY_SIZE, 0),
      frameTable(NUM_FRAMES) {}

// ceil(size / PAGE_SIZE)
int MemoryManager::pagesNeeded(int sizeInBytes) {
    return (sizeInBytes + PAGE_SIZE - 1) / PAGE_SIZE;
}

int MemoryManager::freeFrameCount() const {
    int count = 0;
    for (const auto& f : frameTable)
        if (f.ownerPid == FREE_FRAME) ++count;
    return count;
}

PageTable* MemoryManager::getPageTable(int pid) {
    auto it = pageTables.find(pid);
    return it == pageTables.end() ? nullptr : &it->second;
}

const PageTable* MemoryManager::getPageTable(int pid) const {
    auto it = pageTables.find(pid);
    return it == pageTables.end() ? nullptr : &it->second;
}

// ------------------------------------------------------------------
// Allocation
// ------------------------------------------------------------------
AllocStatus MemoryManager::allocate(int pid, int sizeInBytes) {
    if (sizeInBytes <= 0) return AllocStatus::INVALID_SIZE;
    if (hasMemory(pid))   return AllocStatus::ALREADY_ALLOCATED;

    int pages = pagesNeeded(sizeInBytes);
    if (pages > NUM_FRAMES)                          return AllocStatus::TOO_LARGE;
    if (residentProcessCount() >= MAXIMUM_PROCESSES) return AllocStatus::TOO_MANY_PROCESSES;
    if (pages > freeFrameCount())                    return AllocStatus::NOT_ENOUGH_MEMORY;

    // Frames do NOT have to be contiguous - that is the point of paging
    // (no external fragmentation). Take the first free frames found.
    PageTable pt;
    pt.pid = pid;
    pt.processSize = sizeInBytes;
    pt.entries.resize(pages);

    int page = 0;
    for (int frame = 0; frame < NUM_FRAMES && page < pages; ++frame) {
        if (frameTable[frame].ownerPid != FREE_FRAME) continue;
        frameTable[frame].ownerPid   = pid;
        frameTable[frame].pageNumber = page;
        pt.entries[page].frameNumber = frame;
        pt.entries[page].valid       = true;
        // Clear the frame so a new process never sees an old process's data.
        std::fill(physicalMemory.begin() + frame * PAGE_SIZE,
                  physicalMemory.begin() + (frame + 1) * PAGE_SIZE, 0);
        ++page;
    }

    pageTables[pid] = std::move(pt);
    return AllocStatus::OK;
}

// ------------------------------------------------------------------
// Deallocation
// ------------------------------------------------------------------
bool MemoryManager::deallocate(int pid) {
    auto it = pageTables.find(pid);
    if (it == pageTables.end()) return false;

    for (const auto& entry : it->second.entries) {
        if (!entry.valid) continue;
        frameTable[entry.frameNumber].ownerPid   = FREE_FRAME;
        frameTable[entry.frameNumber].pageNumber = -1;
    }
    pageTables.erase(it);
    return true;
}

// ------------------------------------------------------------------
// Address translation (the MMU)
// ------------------------------------------------------------------
int MemoryManager::translate(int pid, int logicalAddress) const {
    const PageTable* pt = getPageTable(pid);
    if (!pt || logicalAddress < 0 || logicalAddress >= pt->processSize) return -1;

    int page   = logicalAddress / PAGE_SIZE;   // p
    int offset = logicalAddress % PAGE_SIZE;   // d
    if (page >= pt->numPages() || !pt->entries[page].valid) return -1;

    return pt->entries[page].frameNumber * PAGE_SIZE + offset;  // f*PAGE_SIZE + d
}

bool MemoryManager::readByte(int pid, int logicalAddress, uint8_t& out) const {
    int phys = translate(pid, logicalAddress);
    if (phys < 0) return false;
    out = physicalMemory[phys];
    return true;
}

bool MemoryManager::writeByte(int pid, int logicalAddress, uint8_t value) {
    int phys = translate(pid, logicalAddress);
    if (phys < 0) return false;
    physicalMemory[phys] = value;
    return true;
}

bool MemoryManager::loadData(int pid, const std::string& data, int logicalStart) {
    for (size_t i = 0; i < data.size(); ++i)
        if (!writeByte(pid, logicalStart + static_cast<int>(i),
                       static_cast<uint8_t>(data[i])))
            return false;
    return true;
}

bool MemoryManager::readData(int pid, int logicalStart, int length, std::string& out) const {
    out.clear();
    for (int i = 0; i < length; ++i) {
        uint8_t b;
        if (!readByte(pid, logicalStart + i, b)) return false;
        out.push_back(static_cast<char>(b));
    }
    return true;
}

int MemoryManager::internalFragmentation() const {
    int waste = 0;
    for (const auto& [pid, pt] : pageTables)
        waste += pt.numPages() * PAGE_SIZE - pt.processSize;
    return waste;
}

// ------------------------------------------------------------------
// Display
// ------------------------------------------------------------------
void MemoryManager::printFrameTable() const {
    std::cout << "\n===== FRAME TABLE =====\n"
              << std::left << std::setw(8) << "Frame"
              << std::setw(12) << "Owner PID"
              << std::setw(8)  << "Page" << "Phys. range\n";
    for (int f = 0; f < NUM_FRAMES; ++f) {
        if (frameTable[f].ownerPid == FREE_FRAME) continue;  // only show used frames
        std::cout << std::setw(8)  << f
                  << std::setw(12) << frameTable[f].ownerPid
                  << std::setw(8)  << frameTable[f].pageNumber
                  << f * PAGE_SIZE << "-" << (f + 1) * PAGE_SIZE - 1 << "\n";
    }
    std::cout << "(" << freeFrameCount() << " free frames not shown)\n";
}

void MemoryManager::printPageTable(int pid) const {
    const PageTable* pt = getPageTable(pid);
    if (!pt) { std::cout << "\nP" << pid << " has no page table.\n"; return; }
    std::cout << "\n===== PAGE TABLE: P" << pid << " (" << pt->processSize
              << " bytes, " << pt->numPages() << " pages) =====\n"
              << std::left << std::setw(8) << "Page" << std::setw(8) << "Frame" << "Valid\n";
    for (int p = 0; p < pt->numPages(); ++p)
        std::cout << std::setw(8) << p
                  << std::setw(8) << pt->entries[p].frameNumber
                  << (pt->entries[p].valid ? "v" : "i") << "\n";
}

void MemoryManager::printMemoryMap() const {
    std::cout << "\n===== MEMORY MAP (" << NUM_FRAMES << " frames x "
              << PAGE_SIZE << " B, '.' = free) =====\n";
    const int perRow = 16;
    for (int f = 0; f < NUM_FRAMES; ++f) {
        if (f % perRow == 0)
            std::cout << "F" << std::setw(3) << std::left << f << "| ";
        if (frameTable[f].ownerPid == FREE_FRAME) std::cout << std::setw(4) << ".";
        else std::cout << "P" << std::setw(3) << frameTable[f].ownerPid;
        if (f % perRow == perRow - 1) std::cout << "\n";
    }
}

void MemoryManager::printSummary() const {
    std::cout << "\n===== MEMORY SUMMARY =====\n"
              << "Total memory          : " << MEMORY_SIZE << " bytes (" << NUM_FRAMES << " frames)\n"
              << "Used / free frames    : " << usedFrameCount() << " / " << freeFrameCount() << "\n"
              << "Resident processes    : " << residentProcessCount() << " / " << MAXIMUM_PROCESSES << "\n"
              << "Internal fragmentation: " << internalFragmentation() << " bytes\n";
}

// ------------------------------------------------------------------
// Interface used by the scheduler (declared in sos.h)
// ------------------------------------------------------------------

// The script is stored in memory as its lines joined by '\n'.
// Its size decides how many pages the process needs.
bool allocateMemory(ProcessControlBlock& process) {
    int pid = process.processId;

    std::string image;
    std::vector<int> lineStart;
    for (const auto& line : process.script) {
        lineStart.push_back(static_cast<int>(image.size()));
        image += line;
        image += '\n';
    }

    AllocStatus status = memoryManager.allocate(pid, static_cast<int>(image.size()));
    if (status != AllocStatus::OK) {
        std::cout << "[memory] P" << pid << " needs "
                  << MemoryManager::pagesNeeded(static_cast<int>(image.size()))
                  << " page(s), " << memoryManager.freeFrameCount()
                  << " frame(s) free: " << toString(status) << "\n";
        return false;
    }

    memoryManager.loadData(pid, image);   // cannot fail: the space was just allocated
    PageTable* pt = memoryManager.getPageTable(pid);
    pt->lineStart = std::move(lineStart);
    process.pageTable = pt;

    std::cout << "[memory] P" << pid << " got " << pt->numPages() << " page(s) in frame(s)";
    for (const auto& e : pt->entries) std::cout << " " << e.frameNumber;
    std::cout << " (" << memoryManager.freeFrameCount() << " free)\n";
    return true;
}

void freeMemory(ProcessControlBlock& process) {
    int pid = process.processId;
    if (memoryManager.deallocate(pid))
        std::cout << "[memory] P" << pid << " freed its frames ("
                  << memoryManager.freeFrameCount() << " free)\n";
    process.pageTable = nullptr;
}

bool fetchInstruction(const ProcessControlBlock& process, int lineNumber, std::string& out) {
    const PageTable* pt = memoryManager.getPageTable(process.processId);
    if (!pt || lineNumber < 0 || lineNumber >= static_cast<int>(pt->lineStart.size()))
        return false;
    int start = pt->lineStart[lineNumber];
    int end = (lineNumber + 1 < static_cast<int>(pt->lineStart.size()))
                  ? pt->lineStart[lineNumber + 1]
                  : pt->processSize;
    if (!memoryManager.readData(process.processId, start, end - start - 1, out))  // drop '\n'
        return false;
    return true;
}

void showMemory() {
    memoryManager.printMemoryMap();
    memoryManager.printFrameTable();
    memoryManager.printSummary();
}
