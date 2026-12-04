#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <functional>
#include <future>
#include <numeric>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//repeating patterns to match
struct Task {
    static inline std::vector<std::string> patterns;
    static inline std::vector<std::future<void> > tasks;
    static inline const int N_THREADS = 4;

    static int findLength (const std::string& pattern) {
        std::vector<char> mask(pattern.length(), 0);
        for (int l = 1; l <= pattern.length(); l++) {
            std::ranges::fill(mask, 0);
            bool matches = true;
            for (int j = 0; j < pattern.length(); j++) {
                const char &symb = pattern[j];
                char &cell = mask[j % l];
                if (cell != 0 && cell != symb && symb != '?') {
                    matches = false;
                    break;
                }
                if (symb != '?') cell = symb;
            }
            if (matches) {
                return l;
            }
        }
        return pattern.size();
    }

    static void run() {
        std::ifstream inputStream("2026/04.txt");

        if (!inputStream.is_open()) {
            std::cerr << "Failed to open file!\n";
            return;
        }

        std::string line;
        while (std::getline(inputStream, line)) {
            patterns.push_back(line);
        }
        inputStream.close();
        std::atomic<int> cnt = 0;
        for (auto &pattern: patterns) {
            cnt += findLength(pattern);
        }
        std::cout << cnt << std::endl;
    }

    static void runPart2() {
        std::string full;
        {
            size_t allocSize = 0;
            for (const auto& str : patterns) {
                allocSize += str.size();
            }
            full.reserve(allocSize);
        }
        for (const auto& str : patterns) {
            full += str;
        }

        std::cout << findLength(full) << std::endl;
    }
};

//-------------- NOTES AREA ----------------
/*

*/
