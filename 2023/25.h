#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <deque>
#include <array>
#include <functional>
#include <ranges>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//disconnecting graph

struct Task
{
	static inline std::unordered_map<std::string, std::unordered_set<std::string>> map;

	static std::optional<std::array<std::string, 4>> findFull4(std::string node) {
		for (auto& a : map[node]) {
			for (auto& b : map[a]) {
				if (!map[node].contains(b)) continue;
				for (auto& c : map[b]) {
					if (!map[node].contains(c) || !map[a].contains(c)) continue;
					return std::array<std::string, 4>{{node, a, b, c}};
				}
			}
		}
		return std::nullopt;
	}
	static bool isConnected(const std::array<std::string, 4>& a, const std::array<std::string, 4>& b) {
		for (auto& va : a) {
			for (auto& vb : b) {
				if (map[va].contains(vb)) return true;
			}
		}
		return false;
	}

	static bool has4joints(const std::string& nodeA, const std::string& nodeB) {
		std::deque<std::string> q;
		std::unordered_map<std::string, std::string> paths;
		std::unordered_set<std::string> visited;
		auto graph = map;
		for (int loop = 0; loop < 4; loop++) {
			q.clear();
			paths.clear();
			visited.clear();
			bool found = false;
			q.push_back(nodeA);
			visited.insert(nodeA);
			while (!q.empty()) {
				std::string s = q.front();
				q.pop_front();
				if (s == nodeB) {
					found = true;
					break;
				}
				for (auto& n : graph[s]) {
					if (!visited.contains(n)) {
						q.push_back(n);
						paths[n] = s;
						visited.insert(n);
					}
				}
			}
			if (!found) return false;
			std::string backA = nodeB;
			std::string backB = paths[backA];
			graph[backB].erase(backA);
			graph[backA].erase(backB);
			while (backB != nodeA) {
				backA = backB;
				backB = paths[backA];
				graph[backB].erase(backA);
				graph[backA].erase(backB);
			}
		}
		return true;
	}
	static void run() {

		std::ifstream inputStream("2023/25.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		while (std::getline(inputStream, line))
		{
			std::string key;
			std::string val;
			std::stringstream ss(line);
			ss >> key;
			key.pop_back();
			while (ss >> val) {
				map[key].insert(val);
				map[val].insert(key);
			}
		}
		inputStream.close();

		auto it = map.begin();
		int area = 1;
		for (int i=1; i<map.size(); i++) {
			it++;
			if (has4joints(map.begin()->first, it->first))
				area++;
		}
		std::cout << (map.size() - area) * area << std::endl;


		// std::unordered_set<std::string> region {map.begin()->first};
		// std::deque<std::string> queue{map.begin()->first};
		// while (!queue.empty()) {
		// 	auto node = queue.front();
		// 	queue.pop_front();
		// 	for (auto& conn : map[node]) {
		// 		if (region.count(conn)) continue;
		// 		region.insert(conn);
		// 		queue.push_back(conn);
		// 	}
		// }
	}
	static void runPart2() {

	}
};

//-------------- NOTES AREA ----------------
/*

hmmm cliques doesnt seem to be working and rebuilding graph doesnt help
I can probably do pathfinding between nodes?
And like remove edges that I walked, so if there are 4 distenct paths then those verts are in the same region

*/