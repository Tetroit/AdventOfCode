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

#include "GridBase.h"
#include "utils.h"
#include "vec.h"

//counting squares in map
struct Task
{
	static inline DynamicGrid<char> grid;
	static inline std::vector<std::future<void>> tasks;
	static void run() {

		std::ifstream inputStream("2026/03.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		static constexpr auto convert = DefaultConvert<char>();
		grid.fillFromStream(inputStream, convert);
		inputStream.close();

		std::vector<std::vector<int>> points(grid.getHeight(), {});
		for (int y = 0; y<grid.getHeight(); y++) {
			for (int x = 0; x < grid.getWidth(); x++) {
				if (const char val = grid.get(x, y); val == '#') points[y].push_back(x);
			}
		}

		int sum = 0;
		for (int y=0; y<grid.getHeight(); y++) {
			auto& arr = points[y];
			for (int x1i = 0; x1i < arr.size()-1; x1i++) {
				int x1 = arr[x1i];
				for (int x2i = x1i+1; x2i < arr.size(); x2i++) {
					int x2 = arr[x2i];
					int d = x2 - x1;
					if (grid.getHeight() <= y+d) continue;
					if (grid.get(x2, y) == '.') continue;
					if (grid.get(x1, y + d) == '.') continue;
					if (grid.get(x2, y + d) == '.') continue;
					sum++;
				}
			}
		}
		std::cout << sum << std::endl;
	}
	static void runPart2() {
		std::vector<ivec2> points;
		for (int y = 0; y<grid.getHeight(); y++) {
			for (int x = 0; x < grid.getWidth(); x++) {
				if (const char val = grid.get(x, y); val == '#') points.emplace_back(x,y);
			}
		}
		std::atomic<int> sum = 0;

		for (int i1 = 0; i1 < points.size()-1; i1++) {
			ivec2 p1 = points[i1];
			tasks.emplace_back(std::async(std::launch::async, [i1, p1, &points, &sum] {
				for (int i2 = i1+1; i2 < points.size(); i2++) {
				ivec2 p2 = points[i2];
				ivec2 d = p2 - p1;
				ivec2 d90 = {-d.y, d.x};
				ivec2 p3 = p1 + d90;
				ivec2 p4 = p2 + d90;
				if (!grid.inRange(p3.x, p3.y)) continue;
				if (!grid.inRange(p4.x, p4.y)) continue;
				if (grid.get(p3.x, p3.y) == '.') continue;
				if (grid.get(p4.x, p4.y) == '.') continue;
				++sum;
			}
			}));
		}
		std::cout << sum/2 << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/