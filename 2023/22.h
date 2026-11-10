#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <deque>
#include <functional>
#include <numeric>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"
#include "vec.h"

//falling stack of bricks and breaking them
struct Task
{
	struct Brick {
		ivec3 min;
		ivec3 max;
		int id;
		int offset = 0;
	};

	using Grid3D = std::vector<std::vector<std::vector<int>>>;
	static inline Grid3D grid;
	static inline std::vector<Brick> bricks;
	static inline std::unordered_map<int, std::vector<int>> standsOn; //key stands on vals
	static inline std::unordered_map<int, std::vector<int>> supports; //key supports vals

	static void resizeGrid(ivec3 size, int val = 0) {
		grid.emplace_back();
		grid.back().emplace_back();
		grid.back().back().resize(size.z, val);
		grid.back().resize(size.y, grid.back().back());
		grid.resize(size.x, grid.back());
	}
	static void pushDown(Brick& brick) {
		bool floor = false;
		int z = brick.min.z;
		do {
			z--;
			if (z < 1) break;
			for (int x=brick.min.x; x<=brick.max.x; x++) {
				for (int y=brick.min.y; y<=brick.max.y; y++) {
					if (grid[x][y][z] != -1) {
						floor = true;
						break;
					}
				}
				if (floor) break;
			}
		} while (!floor);
		z++;
		int d = std::min(brick.min.z - z, brick.max.z - brick.min.z + 1);
		if (d == 0) return;
		for (int x = brick.min.x; x<=brick.max.x; x++) {
			for (int y = brick.min.y; y<=brick.max.y; y++) {
				for (int dz = 0; dz<d; dz++ ) {
					grid[x][y][z + dz] = brick.id;
					grid[x][y][brick.max.z - dz] = -1;
				}
			}
		}
		brick.offset = brick.min.z - z;
	}
	static void run() {

		std::ifstream inputStream("2023/22.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		int brickID = 0;
		char shit;
		int val;
		while (inputStream >> val)
		{
			Brick brick;
			brick.id = brickID++;
			brick.min.x = val;
			inputStream.ignore(1);
			inputStream >> brick.min.y >> shit >> brick.min.z >> shit >> brick.max.x >> shit >> brick.max.y >> shit >> brick.max.z;
			bricks.emplace_back(brick);
		}
		inputStream.close();
		std::sort(bricks.begin(), bricks.end(), [](const Brick& a, const Brick& b) {
			return a.min.z < b.min.z;
		});
		ivec3 bbMax;
		bbMax = {INT_MIN, INT_MIN, INT_MIN};
		for (auto& brick : bricks) {
			if (bbMax.x < brick.max.x) bbMax.x = brick.max.x;
			if (bbMax.y < brick.max.y) bbMax.y = brick.max.y;
			if (bbMax.z < brick.max.z) bbMax.z = brick.max.z;

		}
		resizeGrid(bbMax + ivec3{1,1,1}, -1);
		for (auto& brick : bricks) {
			for (int x = brick.min.x; x <= brick.max.x; x++) {
				for (int y = brick.min.y; y <= brick.max.y; y++) {
					for (int z = brick.min.z; z <= brick.max.z; z++) {
						grid[x][y][z] = brick.id;
					}
				}
			}
			pushDown(brick);
			int actualZ = brick.min.z - brick.offset;
			if (actualZ == 1) continue;
			std::unordered_set<int> pushedIDs;
			for (int x = brick.min.x; x<=brick.max.x; x++) {
				for (int y = brick.min.y; y<=brick.max.y; y++) {
					int id = grid[x][y][actualZ - 1];
					if (id != -1) {
						if (pushedIDs.contains(id)) continue;
						pushedIDs.insert(id);
						standsOn[brick.id].push_back(id);
						supports[id].push_back(brick.id);
					}
				}
			}
		}
		int cnt = 0;
		for (auto& brick : bricks) {
			bool canDestroy = true;
			for (auto& id : supports[brick.id]) {
				if (standsOn[id].size() == 1) canDestroy = false;
			}
			if (canDestroy) {
				cnt++;
			}
		}
		std::cout << cnt << std::endl;
		//603 high
	}
	static int howManyFalls(int breakID) {
		std::deque<int> toFall {breakID};
		std::unordered_set<int> unstable;
		unstable.insert(breakID);
		int cnt = 0;
		while (!toFall.empty()) {
			int currID = toFall.front();
			toFall.pop_front();
			for (auto& id : supports[currID]) {
				int isHeld = false;
				for (auto& pilar : standsOn[id]) {
					if (!unstable.contains(pilar)) {
						isHeld = true;
					}
				}
				if (!isHeld && !unstable.contains(id)) {
					toFall.push_back(id);
					unstable.insert(id);
					cnt++;
				}
			}
		}
		return cnt;
	}
	static void runPart2() {
		int cnt = 0;
		for (auto& brick : bricks) {
			cnt += howManyFalls(brick.id);
		}
		std::cout << cnt << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/