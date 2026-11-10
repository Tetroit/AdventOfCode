#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <deque>
#include <functional>
#include <ranges>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//transferring low and high signals and turning flip-flops on and off

struct Task
{
	struct Signal {
		static inline int hSgnCnt;
		static inline int lSgnCnt;
		std::string dst;
		std::string src;
		bool val;
	};
	struct Element {
		int type;
		bool val = false;
		std::unordered_map<std::string, bool> memory;

		std::optional<bool> processSignal(const Signal& sgn) {
			switch (type) {
				case 0: {
					if (sgn.val) return std::nullopt;
					val = !val;
					return val;
				}
				case 1: {
					memory[sgn.src] = sgn.val;
					bool res = true;
					for (auto& val : memory | std::views::values) {
						res = res && val;
					}
					return !res;
					break;
				}
				case 2: {
					return sgn.val;
				}
			}
			return std::nullopt;
		}
		void reset() {
			val = false;
			for (auto& val : memory | std::views::values) {
				val = false;
			}
		}
	};
	static inline std::unordered_map<std::string, std::vector<std::string>> map;
	static inline std::unordered_map<std::string, Element> elements;

	static void pushButton() {
		std::deque<Signal> queue;
		Signal::lSgnCnt++;
		for (auto dst : map["broadcaster"]) {
			queue.emplace_back(dst, "broadcaster", false);
			Signal::lSgnCnt++;
		}
		while (!queue.empty()) {
			Signal sgn = queue.front();
			queue.pop_front();
			auto val = elements[sgn.dst].processSignal(sgn);
			if (val.has_value()) {
				for (auto& dst : map[sgn.dst]) {
					if (val.value()) Signal::hSgnCnt++;
					else Signal::lSgnCnt++;
					queue.emplace_back(dst, sgn.dst, val.value());
				}
			}
		}
	}
	template <typename Fn>
	static void pushButtonDebugger(Fn& fn) {
		std::deque<Signal> queue;
		Signal::lSgnCnt++;
		for (auto dst : map["broadcaster"]) {
			queue.emplace_back(dst, "broadcaster", false);
			Signal::lSgnCnt++;
		}
		while (!queue.empty()) {
			Signal sgn = queue.front();
			queue.pop_front();
			fn(sgn);
			auto val = elements[sgn.dst].processSignal(sgn);
			if (val.has_value()) {
				for (auto& dst : map[sgn.dst]) {
					if (val.value()) Signal::hSgnCnt++;
					else Signal::lSgnCnt++;
					queue.emplace_back(dst, sgn.dst, val.value());
				}
			}
		}
	}
	static void run() {

		std::ifstream inputStream("2023/20.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string elStr;
		std::vector<std::string> mapsTo;
		while (inputStream >> elStr)
		{
			Element element;
			if (elStr == "broadcaster")
				element.type = 2;
			else {
				element.type = elStr[0] == '%' ? 0 : 1;
				elStr.erase(0, 1);
			}
			inputStream.ignore(4);
			std::string rest;
			std::getline(inputStream, rest);
			mapsTo = Utils::split(rest, ", ");
			map[elStr] = mapsTo;
			elements[elStr] = element;
		}
		inputStream.close();

		for (auto& [src, dsts] : map) {
			for (auto& dst : dsts) {
				auto& el = elements[dst];
				if (el.type == 1) {
					el.memory[src] = false;
				}
			}
		}
		for (int i=0; i<1000; i++) {
			pushButton();
		}
		std::cout << (long long) Signal::lSgnCnt * (long long) Signal::hSgnCnt << std::endl;
		//896431970 high

	}
	static void runPart2() {
		bool allLoopsFound = false;
		int cnt = 0;
		for (auto& el : elements | std::views::values) {
			el.reset();
		}

		std::unordered_map<std::string, int> loop;
		int foundLoops = 0;
		int targetLoops = elements["ls"].memory.size();
		auto signalObserver = [&](const Signal& sgn) {
			if (sgn.dst == "ls" && sgn.val) {
				std::string val = sgn.val ? "high" : "low";
				std::cout << cnt << ": " << sgn.src << "--" << val << "-->" << sgn.dst << std::endl;
				if (!loop.contains(sgn.src)) {
					foundLoops++;
					loop[sgn.src] = cnt;
					if (foundLoops == targetLoops) {
						allLoopsFound = true;
					}
				}
			}
		};
		do {
			cnt++;
			pushButtonDebugger(signalObserver);
		} while (!allLoopsFound);
		long long lcm = 1;
		for (auto &period: loop | std::views::values) {
			lcm = Utils::lcm(lcm, (long long)period);
		}
		std::cout << lcm << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

so basically all these nodes work like a primitive number representation with funny quirks
flip flops are just bits

0 : --- 0 --- 0 --- 0 --- 0
1 : l-> 1 -h> 0 --- 0 --- 0
2 : l-> 0 -l> 1 -h> 0 --- 0
...
7 : l-> 1 -h> 1 --- 1 --- 0

tho it kinda can be ruined if smth like this happens, then it works smth like addition??

-> 0 -> 0 -> 0 -> 0 -> 0
	\--->---/

then
1:
-> 1 -> 0 -> 0 -> 0 -> 0
	\--->---/

2:
-> 0 -> 1 -> 1 -> 0 -> 0
	\--->---/

4:
-> 0 -> 0 -> 1 -> 1 -> 0
	\--->---/

6:
-> 0 -> 1 -> 0 -> 0 -> 1
	\--->---/

8:
-> 0 -> 0 -> 0 -> 1 -> 1
	\--->---/

junctions work like addition ig?

0:
0 - 0 - 0 - 0 \
				j[l][l]
0 - 0 --------/

2:
0 - 0 - 0 - 0 \
				j[l][h]
0 - 1 --------/

4:
0 - 0 - 1 - 0 \
				j[l][h]
0 - 0 --------/

8:
0 - 0 - 0 - 1 \
				j[h][l]
0 - 0 --------/

10:
0 - 1 - 0 - 1 \
				j[h][h] -> l
0 - 1 --------/

10:
0 - 1 - 0 - 1 \
				j[h][h] -> l
0 - 1 --------/

so technically 2^4 + 2^2 = 10
but that doesnt really work like addition huh..
cuz the next low will be at 14

14:
0 - 1 - 1 - 1 \
				j[l][h] -> l
0 - 1 --------/

uuhhh you know what nvm I will just backtrack what is coming to that node in the end via callbacks,
there surely are some several coprime numbers that I have to multiply to get a large ass number
I KNEW IT!!

*/