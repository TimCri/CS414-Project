#include "sos.h"
#include "MemoryManager.h"
#include <iostream>
#include <sstream>
#include <limits>

ExecutionResult executeOneInstruction(ProcessControlBlock& process) {
    std::string line;
    if (!fetchInstruction(process, process.programCounter, line)) {
        return ExecutionResult::Finished;
    }
    ++process.programCounter;
    std::istringstream input(line);
    std::string op, reg, extra;
    input >> op;
    std::cout << "[cpu] P" << process.processId << ": " << line << '\n';
    auto invalid = [&]() {
        std::cout << "[interpreter] invalid instruction in P" << process.processId << '\n';
        return ExecutionResult::Finished;
    };
    if (op == "END" || op == "DISK" || op == "CPU" ||
        op == "A" || op == "B" || op == "C" || op == "D" || op == "E") {
        if (input >> extra) return invalid();
        if (op == "END") return ExecutionResult::Finished;
        if (op == "DISK") return ExecutionResult::WaitingForDisk;
        return ExecutionResult::Continue;
    }
    if (op != "SET" && op != "ADD" && op != "SUB" && op != "PRINT") return invalid();
    if (!(input >> reg) || reg.size() != 2 || reg[0] != 'R' ||
        reg[1] < '0' || reg[1] >= '0' + REGISTER_COUNT) return invalid();
    int& value = process.registers[reg[1] - '0'];
    if (op == "PRINT") {
        if (input >> extra) return invalid();
        std::cout << "[print] P" << process.processId << ' ' << reg << " = " << value << '\n';
    } else {
        int operand;
        if (!(input >> operand) || (input >> extra)) return invalid();
        long long result = operand;
        if (op == "ADD") result = static_cast<long long>(value) + operand;
        if (op == "SUB") result = static_cast<long long>(value) - operand;
        if (result < std::numeric_limits<int>::min() || result > std::numeric_limits<int>::max()) return invalid();
        value = static_cast<int>(result);
    }
    return ExecutionResult::Continue;
}
