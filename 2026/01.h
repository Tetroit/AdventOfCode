#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <functional>
#include <map>
#include <thread>
#include <regex>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//finding most common numbers
struct Task
{
	static inline std::unordered_map<int, int> fwdmap;
	static inline std::multimap<int, int, std::greater<>> bwdmap;
	static void run() {
		std::ifstream inputStream("2026/01.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		int num = 0;
		while (inputStream >> num)
		{
			fwdmap[num]++;
		}
		inputStream.close();
		for (auto& [el, freq] : fwdmap) {
			bwdmap.emplace(freq, el);
		}
		auto it = bwdmap.begin();
		int res = 1;
		for (int i=0; i<3; i++) {
			res *= (it++)->second;
		}
		std::cout << res << std::endl;
	}
	static void runPart2() {
		auto it = bwdmap.end();
		int res = 1;
		for (int i=0; i<3; i++) {
			res *= (--it)->second;
		}
		std::cout << res << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/