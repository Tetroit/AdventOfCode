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

#include "GridBase.h"
#include "utils.h"
#include "vec.h"

//digging a trench with colors

struct Task
{
	struct Command {
		char dir;
		int n;
		std::string color;
	};
	static inline std::vector<Command> commands;
	static inline const std::unordered_map<char, ivec2> dirs{
		{'R', {1,0}},
		{'L', {-1,0}},
		{'U', {0,-1}},
		{'D', {0, 1}}
	};

	static void run() {

		std::ifstream inputStream("2023/18.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		Command inputCommand;
		while (inputStream >> inputCommand.dir >> inputCommand.n >> inputCommand.color)
		{
			inputCommand.color = inputCommand.color.substr(2, 6);
			commands.push_back(inputCommand);
		}
		inputStream.close();
		int baseW = 0;
		int area = 0;
		int perimeter = 0;
		for (auto& command : commands) {
			perimeter+=command.n;
			ivec2 d = dirs.at(command.dir);
			if (d.y == 0)
				baseW += d.x * command.n;
			else {
				area += baseW * (d.y * command.n);
			}
		}
		std::cout << area + perimeter / 2 + 1 << std::endl;
	}
	static void runPart2() {
		long long baseW = 0;
		long long area = 0;
		long long perimeter = 0;
		const std::unordered_map<int, char> dirIDs{{0, 'R'},{1, 'D'}, {2, 'L'}, {3, 'U'}};
		for (auto& command : commands) {
			long long n = std::stoll(command.color.substr(0, 5), nullptr, 16);
			perimeter += n;
			ivec2 d = dirs.at(dirIDs.at(command.color[5] - '0'));
			if (d.y == 0)
				baseW += n * d.x;
			else {
				area += baseW * (n * d.y);
			}
		}
		std::cout << area + perimeter / 2LL + 1LL << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/