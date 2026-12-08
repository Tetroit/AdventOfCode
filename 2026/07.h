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
#include <utility>
#include <variant>
#include <vector>

#include "utils.h"
#include "vec.h"
#include <deps/eigen-5.0.1/Eigen/Eigen>

//finding shovel in coordinates
struct Task
{
	struct Node;
	using EqMap = std::unordered_multimap<std::string, std::unique_ptr<Node>>;
	static inline std::unordered_map<std::string, std::unique_ptr<std::optional<ivec2>>> positions;

	struct Node {
		std::string name;
		std::optional<ivec2>* posPtr;
		Node(std::string name, std::optional<ivec2> vec) : name(name) {
			posPtr = positions.at(this->name).get();
			if (posPtr->has_value() && !vec.has_value()) return;
			*posPtr = vec;
		}
		Node(std::string name) : Node(std::move(name), std::nullopt){}
		virtual ~Node() = default;
		virtual bool tryResolve(
			const EqMap& pCoords,
			std::unordered_set<std::string>& path,
			std::unordered_set<std::string>& locks){return true;}
	protected:
		static std::pair<bool, ivec2> tryResolveDependency(
			const EqMap& pNodes,
			std::unordered_set<std::string>& path,
			std::unordered_set<std::string>& locks,
			const std::string& dep) {

			if (locks.contains(dep))
				return {false, ivec2()};

			// std::cout << "step " << path.size() << ": trying to resolve " << dep << ":\n";
			bool success = false;
			ivec2 val;
			auto [begin, end] = pNodes.equal_range(dep);
			auto& posLoc = positions.at(dep);
			for (auto i= begin; i!=end; i++) {
				auto& ptr = i->second;
				if (!posLoc->has_value() && !path.contains(dep)) {
					path.insert(dep);
					if (ptr->tryResolve(pNodes, path, locks)) {
						val = posLoc->value();
						success = true;
						path.erase(dep);
						break;
					}
					path.erase(dep);
				}
				if (posLoc->has_value()) {
					val = posLoc->value();
					success = true;
					break;
				}
			}
			if (!success) locks.insert(dep);
			return {success, val};
		}
	};
	struct AddNode : public Node{
		ivec2 add;
		std::string from;
		AddNode(std::string name, ivec2 add, std::string from) : add(add), from(std::move(from)), Node(std::move(name)) {}
		bool tryResolve(
			const EqMap& pNodes,
			std::unordered_set<std::string>& path,
			std::unordered_set<std::string>& locks) override {
			auto [success, val] = tryResolveDependency(pNodes, path, locks, from);
			if (success) {
				*posPtr = val + add;
				locks.clear();
			}
			return posPtr->has_value();
		}
	};
	struct BetweenNode : public Node{
		std::string a;
		std::string b;
		BetweenNode(std::string name, std::string a, std::string b) : a(std::move(a)), b(std::move(b)), Node(std::move(name)) {}
		bool tryResolve(
			const EqMap& pCoords,
			std::unordered_set<std::string>& path,
			std::unordered_set<std::string>& locks) override {
			auto [success1, val1] = tryResolveDependency(pCoords, path, locks, a);
			auto [success2, val2] = tryResolveDependency(pCoords, path, locks, b);
			if (success1 && success2) {
				*posPtr = (val1 + val2) / 2;
				locks.clear();
			}
			return posPtr->has_value();
		}
	};
	struct ExtendNode : public Node{
		std::string a;
		std::string b;
		ExtendNode(std::string name, std::string a, std::string b) : a(std::move(a)), b(std::move(b)), Node(std::move(name)) {}
		bool tryResolve(
			const EqMap& pCoords,
			std::unordered_set<std::string>& path,
			std::unordered_set<std::string>& locks) override {
			auto [success1, val1] = tryResolveDependency(pCoords, path, locks, a);
			auto [success2, val2] = tryResolveDependency(pCoords, path, locks, b);
			if (success1 && success2) {
				*posPtr = val2 - val1 + val2;
				locks.clear();
			}
			return posPtr->has_value();
		}
	};

	static inline EqMap calculationGraph;
	static void diagnostics() {
		int resolved = 0;
		int unresolved = 0;
		for (auto& [key, val] : positions) {
			if (val->has_value()) resolved++;
			else unresolved++;
		}
		std::cout << "Resolved " << resolved << ":" << std::endl;
		for (auto& [key, val] : positions) {
			if (val->has_value()) {
				std::cout << key << '\n';
			}
		}
		std::cout << std::flush;
		std::cout << "Unresolved :" << unresolved << std::endl;
		for (auto& [key, val] : positions) {
			if (!val->has_value()) {
				std::cout << key << '\n';
			}
		}
		std::cout << std::flush;
	}

	enum struct EEqType {
		SET,
		ADD,
		AVERAGE
	};
	struct Equation {
		EEqType type = EEqType::SET;
		int arg1 = 0, arg2 = 0, arg3 = 0;
		ivec2 val;
		void fillRow(Eigen::MatrixXd& mat, Eigen::VectorXd& vec, int row) const {
			if (type == EEqType::SET) {
				mat.row(row << 1 | 0)[arg1 << 1 | 0] = 1;
				vec[row << 1 | 0] = val.x;
				mat.row(row << 1 | 1)[arg1 << 1 | 1] = 1;
				vec[row << 1 | 1] = val.y;
			}
			else if (type == EEqType::ADD) {
				mat.row(row << 1 | 0)[arg1 << 1 | 0] = 1;
				mat.row(row << 1 | 0)[arg2 << 1 | 0] = -1;
				vec[row << 1 | 0] = val.x;
				mat.row(row << 1 | 1)[arg1 << 1 | 1] = 1;
				mat.row(row << 1 | 1)[arg2 << 1 | 1] = -1;
				vec[row << 1 | 1] = val.y;
			}
			else {
				mat.row(row << 1 | 0)[arg1 << 1 | 0] = 2;
				mat.row(row << 1 | 0)[arg2 << 1 | 0] = -1;
				mat.row(row << 1 | 0)[arg3 << 1 | 0] = -1;
				vec[row << 1 | 0] = 0;
				mat.row(row << 1 | 1)[arg1 << 1 | 1] = 2;
				mat.row(row << 1 | 1)[arg2 << 1 | 1] = -1;
				mat.row(row << 1 | 1)[arg3 << 1 | 1] = -1;
				vec[row << 1 | 1] = 0;
			}
		}
	};
	static int ahhFuckIt() {
		std::unordered_map<std::string, int> indexing;
		std::vector<Equation> equations;
		int id = 0;
		for (auto& [key, val] : positions) {
			indexing[key] = id++;
		}
		std::vector<std::unordered_set<int>> dependencies(indexing.size());
		id = 0;
		for (auto& [key, eq] : calculationGraph) {
			if (auto addPtr = dynamic_cast<AddNode*>(eq.get())) {
				int id1 = indexing.at(addPtr->name);
				int id2 = indexing.at(addPtr->from);
				dependencies[id1].insert(id2);
				dependencies[id2].insert(id1);
				equations.push_back(Equation{
					.type = EEqType::ADD,
					.arg1 = id1,
					.arg2 = id2,
					.val = addPtr->add,
				});
			}
			else if (auto btwPtr = dynamic_cast<BetweenNode*>(eq.get())) {
				int id1 = indexing.at(btwPtr->name);
				int id2 = indexing.at(btwPtr->a);
				int id3 = indexing.at(btwPtr->b);
				dependencies[id1].insert(id2);
				dependencies[id1].insert(id3);
				dependencies[id2].insert(id1);
				dependencies[id2].insert(id3);
				dependencies[id3].insert(id1);
				dependencies[id3].insert(id2);
				equations.push_back(Equation{
					.type = EEqType::AVERAGE,
					.arg1 = id1,
					.arg2 = id2,
					.arg3 = id3,
				});
			}
			else {
				int id1 = indexing.at(eq->name);
				dependencies[id1].insert(id);
				equations.push_back(Equation{
					.type = EEqType::SET,
					.arg1 = id1,
					.val = eq->posPtr->value()
				});
			}
			id++;
		}
		Eigen::MatrixXd M;
		M.resize(equations.size() * 2, indexing.size() * 2);
		M.fill(0);
		Eigen::VectorXd a;
		a.resize(equations.size() * 2);
		a.fill(0);
		id = 0;
		for (auto& eq : equations) {
			eq.fillRow(M, a, id++);
		}
		// std::cout << M << std::endl;
		Eigen::VectorXd res = M.completeOrthogonalDecomposition().solve(a);
		int resId = indexing.at("X");
		std::cout << res[resId << 1 | 0] << "," << res[resId << 1 | 1];
		return 0;
	}
	static void run() {

		std::ifstream inputStream("2026/07.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		std::string line;
		int duplicates = 0;
		while (std::getline(inputStream, line))
		{
			auto words = Utils::split(line, ' ');
			if (calculationGraph.contains(words[0]))
				duplicates++;
			if (words[2] == "at") {
				size_t comaPos = words[3].find_first_of(',');
				int x = std::stoi(words[3].substr(0, comaPos));
				int y = std::stoi(words[3].substr(comaPos+1));
				positions.try_emplace(words[0], std::make_unique<std::optional<ivec2>>(std::nullopt));
				calculationGraph.emplace(words[0], std::make_unique<Node>(words[0], ivec2{x,y}));
			}
			else if (words[2] == "between") {
				positions.try_emplace(words[0], std::make_unique<std::optional<ivec2>>(std::nullopt));
				positions.try_emplace(words[3], std::make_unique<std::optional<ivec2>>(std::nullopt));
				positions.try_emplace(words[5], std::make_unique<std::optional<ivec2>>(std::nullopt));
				calculationGraph.emplace(words[0], std::make_unique<BetweenNode>(words[0], words[3], words[5]));
				// calculationGraph.emplace(words[5], std::make_unique<ExtendNode>(words[5], words[3], words[0]));
				// calculationGraph.emplace(words[3], std::make_unique<ExtendNode>(words[3], words[5], words[0]));
			}
			else {
				size_t comaPos = words[2].find_first_of(',');
				int x = std::stoi(words[2].substr(0, comaPos));
				int y = std::stoi(words[2].substr(comaPos+1));
				positions.try_emplace(words[0], std::make_unique<std::optional<ivec2>>(std::nullopt));
				positions.try_emplace(words[4], std::make_unique<std::optional<ivec2>>(std::nullopt));
				calculationGraph.emplace(words[0], std::make_unique<AddNode>(words[0], ivec2{x,y}, words[4]));
				// calculationGraph.emplace(words[4], std::make_unique<AddNode>(words[4], ivec2{-x,-y}, words[0]));
			}
		}
		inputStream.close();
		std::cout << duplicates << std::endl;
		auto& it = calculationGraph.equal_range("SHOVEL").first->second;
		std::unordered_set<std::string> path{"SHOVEL"};
		std::unordered_set<std::string> locks{};
		if (it->tryResolve(calculationGraph, path, locks)) {
			ivec2 res = it->posPtr->value();
			std::cout << res.x << ',' << res.y << std::endl;
		}
	}
	static void runPart2() {
		diagnostics();
		ahhFuckIt();
	}
};

//-------------- NOTES AREA ----------------
/*

*/