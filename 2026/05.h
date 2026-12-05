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

//pushing microwave buttons

struct Task
{

	struct Op {
		virtual ~Op() = default;
		virtual int apply(int val) = 0;
	};
	struct NullOp : public Op {
		int apply(int val) override {
			return val;
		}
	};
	struct InputOp : public Op {
		int inputVal = 0;
		InputOp(int in) : inputVal(in){}
		int apply(int val) override {
			return val * 10 + inputVal;
		}
	};
	struct MultOp : public Op{
		int inputVal = 0;
		MultOp(int in) : inputVal(in){}
		int apply(int val) override {
			return val * inputVal;
		}
	};
	struct DivOp : public Op {
		int inputVal;
		DivOp(int in) : inputVal(in){}
		int apply(int val) override {
			return val / inputVal;
		}
	};
	struct ReplOp : public Op {
		int from;
		int to;
		ReplOp(int in1, int in2) : from(in1), to(in2) {}
		int apply(int val) override {
			if (val == 0 && from == 0) return to;
			int mult = 1;
			int res = 0;
			while (val != 0) {
				int digit = val % 10;
				val /= 10;
				if (digit == from) digit = to;
				res += mult * digit;
				mult *= 10;
			}
			return res;
		}
	};
	struct OctOp : public Op {
		int apply(int val) override {
			int mult = 1;
			int res = 0;
			while (val != 0) {
				int digit = val & 0b111;
				val >>= 3;
				res += mult * digit;
				mult *= 10;
			}
			return res;
		}
	};

	struct RemoveOp : public Op {
		int apply (int val) override {
			return val/10;
		}
	};

	static inline std::vector<std::unique_ptr<Op>> ops;

	static void recurse(int val, int it, std::unordered_set<int>& collection, int limit) {
		collection.insert(val);
		if (it == limit) return;
		for (auto& op : ops) {
			int newVal = op->apply(val);
			recurse(newVal, it+1, collection, limit);
		}
	}
	static void run() {

		std::ifstream inputStream("2026/05.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		while (std::getline(inputStream, line))
		{
			auto words = Utils::split(line, ' ');
			for (auto& word : words) {
				auto val = word.substr(1, word.length() - 2);
				if (val == "oct") ops.push_back(std::make_unique<OctOp>());
				else if (val == "bksp") ops.push_back(std::make_unique<RemoveOp>());
				else if (val[0] == '*') ops.push_back(std::make_unique<MultOp>(val[1] - '0'));
				else if (val[0] == '/') ops.push_back(std::make_unique<DivOp>(val[1] - '0'));
				else if (val.length() == 1) ops.push_back(std::make_unique<InputOp>(val[0] - '0'));
				else ops.push_back(std::make_unique<ReplOp>(val[0] - '0', val[3] - '0'));
			}
		}
		inputStream.close();
		std::unordered_set<int> possible;
		recurse(0, 0, possible, 3);
		std::cout << std::accumulate(possible.begin(), possible.end(), 0) << std::endl;
	}
	static void runPart2() {
		std::unordered_set<int> possible{0};
		std::deque<int> queue{0};
		while (!queue.empty()) {
			auto val = queue.front();
			queue.pop_front();
			for (auto& op : ops) {
				int newVal = op->apply(val);
				if (newVal >= 10000) continue;
				if (possible.contains(newVal)) continue;
				queue.push_back(newVal);
				possible.insert(newVal);
			}
		}
		std::cout << std::accumulate(possible.begin(), possible.end(), 0) << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

*/