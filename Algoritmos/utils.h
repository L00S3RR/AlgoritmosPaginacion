#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

// Parse comma-separated page sequence
inline std::vector<int> parsePageSequence(const std::string& input) {
    std::vector<int> pages;
    std::stringstream ss(input);
    std::string token;

    while (std::getline(ss, token, ',')) {
        // Trim whitespace
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);

        if (!token.empty()) {
            try {
                pages.push_back(std::stoi(token));
            } catch (...) {
                // Skip invalid tokens
            }
        }
    }
    return pages;
}

// Convert integer to string
inline std::string intToStr(int value) {
    return std::to_string(value);
}

// Format percentage
inline std::string formatPercent(double value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.1f%%", value);
    return buffer;
}

// Format memory size (bytes to MB)
inline std::string formatMemoryMB(size_t bytes) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.1f MB", bytes / (1024.0 * 1024.0));
    return buffer;
}

// Format memory size (bytes to GB)
inline std::string formatMemoryGB(size_t bytes) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    return buffer;
}

// Format large number with commas
inline std::string formatNumber(double value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.0f", value);
    return buffer;
}

#endif // UTILS_H
