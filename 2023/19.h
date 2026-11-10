#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <functional>
#include <numeric>
#include <thread>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "utils.h"

//Accepting or rejecting by conditions

struct Task
{
	struct xmas {
		std::unordered_map<char, int> data;
		int score() {
			return std::accumulate(data.begin(), data.end(), 0, [](int val, const auto& pair) {
				return val + pair.second;
			});
		}
	};
	struct Condition {
		char valName;
		char sgn;
		int val;
		std::string dst;

		bool operator()(const xmas& var) const {
			if (sgn == '<') {
				return var.data.at(valName) < val;
			}
			else {
				return var.data.at(valName) > val;
			}
		}
	};
	struct Range {
		std::unordered_map<char, std::pair<int, int>> channels;
		long long size() const {
			long long res = 1;
			for (auto& [name, range] : channels) {
				if (range.second < range.first) return 0;
				res *= (range.second - range.first + 1);
			}
			return res;
		}
		[[nodiscard]] std::pair<Range, Range> filter(const Condition& condition) const {
			Range trueRange = *this;
			Range falseRange = *this;

			auto& trueRangeCh = trueRange.channels[condition.valName];
			auto& falseRangeCh = falseRange.channels[condition.valName];
			if (condition.sgn == '<') {
				trueRangeCh.second = std::min(trueRangeCh.second, condition.val - 1);
				falseRangeCh.first = std::max(falseRangeCh.first, condition.val);
			}
			else {
				trueRangeCh.first = std::max(trueRangeCh.first, condition.val + 1);
				falseRangeCh.second = std::min(falseRangeCh.second, condition.val);
			}

			return {trueRange, falseRange};
		}
	};
	struct Branch {
		std::vector<Condition> conditions;
		std::string dst;

		std::string operator()(const xmas& var) {
			for (auto & condition : conditions) {
				if (condition(var)) return condition.dst;
			}
			return dst;
		}

		long long acceptedInRange(Range range, const std::unordered_map<std::string, Branch>& nodes) const {
			static auto tryEval = [](const Range& r, const std::string& dst, long long& cnt) {
				if (dst == "A") {
					cnt+=r.size();
					return true;
				}
				if (dst == "R") {
					return true;
				}
				return false;
			};

			Range trueRange;
			long long total = 0;

			for (auto& condition : conditions) {
				std::tie(trueRange, range) = range.filter(condition);
				if (trueRange.size() == 0) continue;
				if (!tryEval(trueRange, condition.dst, total))
					total += nodes.at(condition.dst).acceptedInRange(trueRange, nodes);

				if (range.size() == 0) return total;
			}
			if (!tryEval(range, dst, total))
				total += nodes.at(dst).acceptedInRange(range, nodes);
			return total;
		}
	};



	static inline std::unordered_map<std::string, Branch> nodes;
	static inline std::vector<xmas> tests;
	static void run() {
		std::ifstream inputStream("2023/19.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		int inStage = 0;
		while (std::getline(inputStream, line))
		{
			if (line.empty()) {
				inStage++;
				continue;
			}
			if (inStage == 0) {
				Branch branch;
				int bracketPos = line.find('{');
				std::string key = line.substr(0, bracketPos);
				std::string branchStr = line.substr(bracketPos + 1, line.length() - 2 - bracketPos);
				auto conditionStrs = Utils::split(branchStr, ',');
				for (auto& conditionStr : conditionStrs) {
					int twoDotPos = conditionStr.find(':');
					if (twoDotPos == -1) {
						branch.dst = conditionStr;
						continue;
					}
					Condition condition;
					condition.valName = conditionStr[0];
					condition.sgn = conditionStr[1];
					condition.dst = conditionStr.substr(twoDotPos + 1, conditionStr.length() - 1 - twoDotPos);
					condition.val = std::stoi(conditionStr.substr(2, twoDotPos - 2));
					branch.conditions.push_back(condition);
				}
				nodes[key] = branch;
			}
			else {
				xmas test;
				line = line.substr(1, line.length() - 2);
				auto varsStr = Utils::split(line, ',');
				for (auto& varStr : varsStr) {
					test.data[varStr[0]] = std::stoi(varStr.substr(2, varStr.length() - 2));
				}
				tests.push_back(test);
			}
		}
		inputStream.close();
		int sum = 0;
		for (auto& test : tests) {
			std::string res = "in";
			do {
				res = nodes.at(res)(test);
			} while (res != "A" && res != "R");
			if (res == "A")
				sum += test.score();
		}
		std::cout << sum << std::endl;
	}
	static void runPart2() {
		Range start;
		start.channels = {
			{'x', {1,4000}},
			{'m', {1,4000}},
			{'a', {1,4000}},
			{'s', {1,4000}},
		};
		std::cout << nodes.at("in").acceptedInRange(start, nodes) << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/