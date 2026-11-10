#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <deque>
#include <functional>
#include <queue>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

#include "GridBase.h"
#include "utils.h"
#include "vec.h"

//Maze with one way passages and longest path

struct Task
{
	static inline DynamicGrid<char> grid;
	static inline const std::vector<ivec2> dirVecs{{1,0}, {0,1}, {-1,0}, {0,-1}};
	static inline const std::vector<char> dirBlocks{'>', 'v', '<', '^'};

	static int findLongest(std::unordered_map<int, std::unordered_map<int,int>>& graph, int start, std::unordered_set<int>& visited, bool& deadEnd) {
		int max = 0;
		for (auto [node, dist] : graph[start]) {
			if (visited.contains(node)) continue;
			visited.insert(node);
			deadEnd = false;
			int score = dist + findLongest(graph, node, visited, deadEnd);
			if (score > max && !deadEnd) max = score;
			visited.erase(node);
		}
		if (max == 0 && start != 1)
			deadEnd = true;
		else
			deadEnd = false;
		return max;
	}
	static void run() {

		std::ifstream inputStream("2023/23.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		grid.fillFromStream(inputStream, DefaultConvert<char>());
		inputStream.close();

		ivec2 start = {1,0};
		ivec2 end = {grid.getWidth()-2,grid.getHeight()-1};
		std::unordered_map<ivec2, int, ivec2hash> nodes {{start, 0}, {end, 1}};
		int id = 2;
		grid.foreachCoord([&](int x, int y) {
			char val = grid.get(x,y);
			if (val != '.') return;
			int ptrs = 0;
			for (auto [nx, ny] : grid.getNeighbourCoords4(x,y)) {
				char nval = grid.get(nx,ny);
				if (nval != '#') ptrs++;
			}
			if (ptrs > 2) nodes.emplace(ivec2(x,y), id++);
		});
		std::unordered_map<int, std::unordered_map<int,int>> graph;
		std::deque<std::pair<ivec2, int>> queue;
		queue.emplace_back(start, 1);
		while (!queue.empty()) {
			auto [p, dir] = queue.front();
			int nodeS = nodes[p];
			queue.pop_front();
			int dist = 0;
			while (true) {
				dist++;
				p = p + dirVecs.at(dir);
				auto nodeLoc = nodes.find(p);
				if (nodeLoc != nodes.end()) {
					graph[nodeS][nodeLoc->second] = dist;
					for (int d = 0; d < 4; d++) {
						ivec2 np = p + dirVecs[d];
						if (!grid.inRange(np.x, np.y)) continue;
						if (grid.get(np.x, np.y) == dirBlocks[d])
							queue.emplace_back(p, d);
					}
					break;
				}
				for (int d = 0; d < 4; d++) {
					if (d == (dir + 2) % 4) continue;
					ivec2 np = p + dirVecs.at(d);
					if (!grid.inRange(np.x, np.y)) continue;
					if (grid.get(np.x,np.y) == '#') continue;
					dir = d;
					break;
				}
			}
		}
		std::unordered_set<int> visited {0};
		bool deadEnd = false;
		std::cout << findLongest(graph, 0, visited, deadEnd) << std::endl;
	}

	static void runPart2() {
		ivec2 start = {1,0};
		ivec2 end = {grid.getWidth()-2,grid.getHeight()-1};
		std::unordered_map<ivec2, int, ivec2hash> nodes {{start, 0}, {end, 1}};
		int id = 2;
		grid.foreachCoord([&](int x, int y) {
			char val = grid.get(x,y);
			if (val != '.') return;
			int ptrs = 0;
			for (auto [nx, ny] : grid.getNeighbourCoords4(x,y)) {
				char nval = grid.get(nx,ny);
				if (nval == '>' || nval == 'v') ptrs++;
			}
			if (ptrs > 2) nodes.emplace(ivec2(x,y), id++);
		});
		std::unordered_map<int, std::unordered_map<int,int>> graph;
		for (const auto& [pos, sNode] : nodes) {
			for (int sdir = 0; sdir < 4; sdir++) {
				int dir = sdir;
				ivec2 p = pos;
				int dist = 0;
				auto next = p + dirVecs.at(dir);
				if (!grid.inRange(next.x, next.y)) continue;
				if (grid.get(next.x, next.y) == '#') continue;
				while (true) {
					dist++;
					p = p + dirVecs.at(dir);
					auto nodeLoc = nodes.find(p);
					if (nodeLoc != nodes.end()) {
						if (graph[sNode].contains(nodeLoc->second)) {
							if (graph[sNode][nodeLoc->second] < dist)
								graph[sNode][nodeLoc->second] = dist;
						}
						else
							graph[sNode][nodeLoc->second] = dist;
						break;
					}
					for (int d = 0; d < 4; d++) {
						if (d == (dir + 2) % 4) continue;
						ivec2 np = p + dirVecs.at(d);
						if (!grid.inRange(np.x, np.y)) continue;
						if (grid.get(np.x,np.y) == '#') continue;
						dir = d;
						break;
					}
				}
			}
		}
		std::unordered_set<int> visited {0};
		bool deadEnd = false;
		std::cout << findLongest(graph, 0, visited, deadEnd) << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

okay hahah even though ^ and < can theoretically be on the map, the map has none of them, so all slopes are either down or right
moreover all crossroads are surrounded by slopes, this means that we can make a directed graph with defined incoming and outcoming directions

*/