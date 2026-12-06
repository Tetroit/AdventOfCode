#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <functional>
#include <ranges>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"
#include <array>
#include <deque>
#include <future>

#include "vec.h"

//square grid of lights and triangulation
struct Task
{
	static inline std::unordered_map<int, std::vector<int>> graph;
	static inline std::vector<int> corners;
	static inline std::unordered_map<int, std::array<int, 4>> cornerDists;

	static void fillCornerCoords() {
		std::vector<std::future<void>> tasks;
		tasks.reserve(4);
		for (const auto& key : graph | std::views::keys) {
			cornerDists.emplace(key, std::array<int,4>{});
		}
		for (int i=0; i<4; i++) {
			tasks.push_back(std::async(std::launch::async,[i] {
				auto& cornerId = corners[i];
				cornerDists.at(cornerId)[i] = 0;
				std::deque<std::pair<int, int>> queue {{cornerId, 0}};
				std::unordered_set<int> visited{cornerId};
				while (!queue.empty()) {
					auto [node, steps] = queue.front();
					queue.pop_front();
					for (auto val : graph.at(node)) {
						if (visited.contains(val)) continue;
						cornerDists.at(val)[i] = steps + 1;
						queue.emplace_back(val, steps+1);
						visited.insert(val);
					}
				}
			}));
		}
		for (auto& task : tasks) {
			task.get();
		}
	}
	static void run() {

		std::ifstream inputStream("2026/06.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		{
			int key, val;
			while (inputStream >> key)
			{
				inputStream.ignore(1);
				auto& arr = graph[key];
				while (inputStream >> val) {
					arr.push_back(val);
					graph[val].push_back(key);
					if (inputStream.peek() == '\n') break;
					inputStream.ignore(1);
				}
			}
			inputStream.close();
		}
		for (auto& [key, val] : graph) {
			if (val.size() == 2) corners.push_back(key);
		}
		fillCornerCoords();
		int maxDist = 0;
		int maxId = 0;
		for (auto& [key, arr] : cornerDists) {
			int closestCorner = *std::ranges::min_element(arr);
			if (closestCorner > maxDist) {
				maxId = key;
				maxDist = closestCorner;
			}
		}
		std::cout << maxId << std::endl;
	}
	static void runPart2() {
		constexpr std::array<ivec2, 3> triangulationCoords{{
			{47,30},
			{29,59},
			{56,35},
		}};
		int corn1 = cornerDists.at(corners.at(1)).at(0);
		int corn2 = cornerDists.at(corners.at(2)).at(0);
		int axisLength = (corn1 == corn2) ? corn1 : std::min(corn1, corn2);
		int referenceCornerID = axisLength == corn1 ? 1 : 2;
		auto localCoordOf = [referenceCornerID, axisLength](int id) -> ivec2 {
			int d0 = cornerDists.at(id).at(0);
			int d1 = cornerDists.at(id).at(referenceCornerID);
			int dy = (d0 + d1 - axisLength)/2;
			return {d0 - dy, dy};
		};
		ivec2 l1 = localCoordOf(2) - localCoordOf(1);
		ivec2 l2 = localCoordOf(3) - localCoordOf(1);
		ivec2 l3 = localCoordOf(2026) - localCoordOf(1);
		ivec2 g1 = triangulationCoords.at(1) - triangulationCoords.at(0);
		ivec2 g2 = triangulationCoords.at(2) - triangulationCoords.at(0);
		int det  = l1.x * l2.y - l2.x * l1.y;
		int detA = g1.x * l2.y - g2.x * l1.y;
		int detB = l1.x * g2.x - l2.x * g1.x;
		int detC = g1.y * l2.y - g2.y * l1.y;
		int detD = l1.x * g2.y - l2.x * g1.y;
		ivec2 cg = {(detA * l3.x + detB * l3.y)/det, (detC * l3.x + detD * l3.y)/det};
		ivec2 D_g = triangulationCoords.at(0) + cg;
		std::cout << D_g.x << ',' << D_g.y << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

	M = [a b]
		[c d]
	
	L_i = [lx_i]
		  [ly_i]
	
	G_i = [gx_i]
		  [gy_i]
	
	M * L1 = G1
	a*lx1+b*ly1 = gx1
	c*lx1+g*ly1 = gy1
	M * L2 = G2
	a*lx2+b*ly2 = gx2
	c*lx2+d*ly2 = gy2
	----------------------------------
	a*lx1+b*ly1 = gx1
	a*lx2+b*ly2 = gx2
	det = lx1 * ly2 - lx2 * ly1
	det1 = gx1 * ly2 - gx2 * ly1
	det2 = lx1 * gx2 - lx2 * gx1

	c*lx1+g*ly1 = gy1
	c*lx2+g*ly2 = gy2
	det = lx1 * ly2 - lx2 * ly1 - same as first
	...

	-------------------------------------
	gx3 = a*lx3 + b*ly3
	gy3 = c*lx3 + d*ly3
	
	gx3 = (det1*lx3 + det2*ly3)/det
*/