#include "ScriptLoader.h"
#include <fstream>
#include <iostream>

bool loadScript(const std::string& path, std::vector<std::string>& script) {
    script.clear();
    std::ifstream file(path);
    if (!file) { std::cerr << "Cannot open " << path << '\n'; return false; }
    std::string line;
    while (std::getline(file, line)) {
        line = line.substr(0, line.find('#'));
        auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos) continue;
        script.push_back(line.substr(first, line.find_last_not_of(" \t\r") - first + 1));
    }
    if (file.bad() || script.empty()) { script.clear(); std::cerr << "Empty or unreadable script\n"; return false; }
    return true;
}
