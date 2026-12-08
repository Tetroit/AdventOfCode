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

//creating password dynamically
struct Task
{
	static inline std::string seq;
	static inline long long passwordStart;
	static inline int passwordLength;
	static void run() {

		std::ifstream inputStream("2026/08.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string token;
		inputStream >> token >> seq;
		inputStream >> token >> token >> passwordStart;
		inputStream >> token >> token >> passwordLength;
		inputStream.close();
		int s = 0;
		std::string pass = seq;
		while (true) {
			for (int i = s*2; i>=s; i--) {
				pass.push_back(pass[i]);
			}
			s++;
			if (pass.length() > passwordLength + passwordStart) {
				std::cout << pass.substr(passwordStart - 1, passwordLength) << std::endl;
				break;
			}
		}
	}
	static std::pair<long long, long long> findIteration(long long s, long long pos) {
		double a = 0.5;
		double b = 0.5;
		double c = s - pos;
		double det = sqrt(b*b - 4*a*c);
		double r1 = (det - b)/2/a;
		long long r1_i = static_cast<long long>(r1);
		double test = r1 * (r1 + 1)/2 + s;
		long long start = r1_i * (r1_i + 1) / 2 + s;
		long long rest = pos - start;
		return {r1_i, rest};
	}
	static void runPart2() {
		passwordStart+=100000000000000;
		for (int i=0; i<passwordLength; i++) {
			long long pos = passwordStart + i - 1;
			while (pos >= seq.length()) {
				auto [it, rest] = findIteration(seq.length(), pos);
				pos = it*2 - rest;
			}
			std::cout << seq[pos];
		}
		std::cout << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

12 i=0
121 i=1
12112 i=2
12112211 i=3
121122111221 i=4
12|3|45|678|9abc| L_i = s + i*(i+1)/2
i(L): i^2/2 + i/2 + s - L = 0
L_(k-1) <= a_0 < L_k
a_i = (k-1) * 2 - rest

12|3|45|678|


*/