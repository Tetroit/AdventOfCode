#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <functional>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//reading instructions and moving
struct Task
{
	static inline const std::string seq = "roygbv";
	static inline std::string algo;
	static inline const std::unordered_map<char, int> index{
		{'r', 0},
		{'o', 1},
		{'y', 2},
		{'g', 3},
		{'b', 4},
		{'v', 5}
	};
	static void run() {

		std::ifstream inputStream("2026/02.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::getline(inputStream, algo);
		inputStream.close();
		int loop = 0;
		int stride = 0;
		for (auto ch : algo) {
			int id = index.at(ch);
			if (id <= stride)
				loop++;
			stride = id;
		}
		std::cout << loop * seq.size() + stride << std::endl;
	}
	static void runPart2() {
		int maxPriority = 0;
		const int totalMaxPriority = seq.size() - 1;
		static const std::unordered_map<char, int> priorityMap = {
			{'r', 0},
			{'v', 1},
			{'b', 2},
			{'g', 3},
			{'y', 4},
			{'o', 5}
		};
		for (char i : algo) {
			int priority = priorityMap.at(i);
			if (priority < 0) priority += seq.size();
			maxPriority = std::max(maxPriority, priority);
			if (maxPriority == totalMaxPriority) {
				break;
			}
		}
		std::cout << algo.size() * seq.size() - maxPriority << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/