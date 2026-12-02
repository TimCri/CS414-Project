// main.cpp - 
// Console interface for the Simple Operating System.
#include "sos.h"
#include <iostream>

Scheduler* globalScheduler = nullptr;

int main() {
    Scheduler scheduler;
    globalScheduler = &scheduler;

    // Sample scripts (Person 3 will replace these with real script files).
    std::vector<std::vector<std::string>> samples = {
        {"A", "B", "C", "D", "E", "END"},
        {"A", "DISK", "B", "C", "END"},
        {"A", "B", "END"}};
    size_t nextSample = 0;

    while (true) {
        std::cout << "=== Simple Operating System ===\n"
                  << "1) Create a process\n"
                  << "2) Run one turn\n"
                  << "3) Run until all processes finish\n"
                  << "4) Show status\n"
                  << "5) Show memory\n"
                  << "0) Quit\n> ";
        int choice;
        if (!(std::cin >> choice)) break;
        if (choice == 0) break;
        switch (choice) {
            case 1:
                scheduler.createProcess(samples[nextSample++ % samples.size()]);
                break;
            case 2: scheduler.step(); break;
            case 3: scheduler.run(); break;
            case 4: scheduler.showStatus(); break;
            case 5: showMemory(); break;
            default: std::cout << "Please choose 0 to 5.\n";
        }
    }
    return 0;
}
