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

#include "GridBase.h"
#include "utils.h"

//deducing missing wires
struct Task {
    static inline const std::unordered_map<char, int> costs{
        {'|', 2},
        {'-', 3},
        {'F', 5},
        {'7', 7},
        {'L', 11},
        {'J', 13}
    };
    static inline const std::unordered_map<uint8_t, char> openMaskEls{
        {0b0101, '-'},
        {0b1010, '|'},
        {0b0011, 'L'},
        {0b0110, 'J'},
        {0b1100, '7'},
        {0b1001, 'F'},
    };
    static inline const std::unordered_map<uint8_t, char> openMaskRev{
        {'-', 0b0101},
        {'|', 0b1010},
        {'L', 0b0011},
        {'J', 0b0110},
        {'7', 0b1100},
        {'F', 0b1001},
    };
    static inline const std::unordered_map<uint8_t, char> closeMaskEls{
        {0b0101, '|'},
        {0b1010, '-'},
        {0b0011, '7'},
        {0b0110, 'F'},
        {0b1100, 'L'},
        {0b1001, 'J'},
    };

    static int getCost(char type, int x, int y) {
        if (type == '.' || type == '#') return 0;
        return costs.at(type) * (1 + x * 1000 + y);
    }

    static int getNextDir(char type, int dir) {
        switch (type) {
            case '7': {
                if (dir == 0) return 3;
                if (dir == 1) return 2;
                return -1;
            }
            case 'F': {
                if (dir == 1) return 0;
                if (dir == 2) return 3;
                return -1;
            }
            case 'L': {
                if (dir == 2) return 1;
                if (dir == 3) return 0;
                return -1;
            }
            case 'J': {
                if (dir == 3) return 2;
                if (dir == 0) return 1;
                return -1;
            }
            case '-': {
                if (dir == 0) return 0;
                if (dir == 2) return 2;
            }
            case '|': {
                if (dir == 1) return 1;
                if (dir == 3) return 3;
            }
            default: return -1;
        }
    }

    static inline DynamicGrid<char> map;

    static void run() {
        std::ifstream inputStream("2026/09.txt");

        if (!inputStream.is_open()) {
            std::cerr << "Failed to open file!\n";
            return;
        }

        map.fillFromStream(inputStream, DefaultConvert<char>());
        inputStream.close();
        bool changed = false;
        do {
            changed = false;
            map.foreachCoord([&changed](int x, int y) {
                uint8_t closeMask = 0;
                uint8_t openMask = 0;
                if (map.get(x, y) != '.') return;
                for (int dir = 0; dir < 4; dir++) {
                    auto cell = map.getInDir(x, y, dir);
                    const uint8_t bit = 1 << dir;
                    if (!cell.has_value()) {
                        closeMask |= bit;
                        continue;
                    }
                    if (cell.value() == '.') continue;
                    if (cell.value() == '#') {
                        closeMask |= bit;
                        continue;
                    }
                    int oppositeDir = (dir + 2) % 4;
                    if (openMaskRev.at(cell.value()) & (1 << oppositeDir)) {
                        openMask |= bit;
                    } else {
                        closeMask |= bit;
                    }
                }
                auto it = openMaskEls.find(openMask);
                if (it != openMaskEls.end()) {
                    map.set(x, y, it->second);
                    changed = true;
                }
                it = closeMaskEls.find(closeMask);
                if (it != closeMaskEls.end()) {
                    map.set(x, y, it->second);
                    changed = true;
                }
            });
        } while (changed);
        long long res = 0;
        map.foreachCoord([&res](int x, int y) {
            res += getCost(map.get(x, y), x, y);
        });
        std::cout << res << std::endl;
        map.print(DefaultConvert<char>());
    }

    static std::vector<std::pair<int, int> >
    floodSegment(DynamicGrid<int> &segments, int startX, int startY, int segID) {
        auto startEl = map.get(startX, startY);
        if (startEl == '.' || startEl == '#') return {};
        auto code = openMaskRev.at(startEl);
        segments.set(startX, startY, segID);
        std::vector<std::pair<int, int> > tiles = {{startX, startY}};
        for (int i = 0; i < 4; i++) {
            if (!(code & (1 << i))) continue;
            int x = startX;
            int y = startY;
            int dir = i;
            do {
                if (map.moveInDir(x, y, dir)) {
                    char symb = map.get(x, y);
                    if (symb == '.') {
                        break;
                    }
                    dir = getNextDir(symb, dir);
                    segments.set(x, y, segID);
                    tiles.emplace_back(x, y);
                }
            } while (true);
        }
        return tiles;
    }

    static void runPart2() {
        DynamicGrid<int> segments;
        segments.resize(map.getWidth(), map.getHeight());
        std::vector<int> clusterIDs;
        int merges = 0;
        int nextSegment = 0;
        segments.clear(-1);
        map.foreachCoord([&segments, &nextSegment](int x, int y) {
            if (segments.get(x, y) != -1) return;
            auto tile = map.get(x, y);
            if (tile == '.' || tile == '#') return;
            floodSegment(segments, x, y, nextSegment++);
        });
        clusterIDs.resize(nextSegment);
        std::iota(clusterIDs.begin(), clusterIDs.end(), 0);
        bool changed = false;

        auto mergeCluster = [&](int id1, int id2) {
            int newID = std::min(id1, id2);
            for (auto &val: clusterIDs) {
                if (val == id1 || val == id2) val = newID;
            }
        };
        auto connectTile = [&](int x, int y, std::vector<int> &segs) {
            if (segs.empty()) {
                int newID = nextSegment++;
                clusterIDs.push_back(newID);
                segments.set(x, y, newID);
                return;
            }
            segments.set(x, y, segs.at(0));
            if (segs.size() == 2) {
                mergeCluster(segs.at(0), segs.at(1));
            }
        };
        do {
            changed = false;
            map.foreachCoord([&](int x, int y) {
                uint8_t closeMask = 0;
                uint8_t openMask = 0;
                auto wireX = x;
                auto wireY = y;
                auto wireDir = 0;
                std::vector<int> wireClusters = {};
                if (map.get(x, y) != '.') return;
                for (int dir = 0; dir < 4; dir++) {
                    auto cell = map.getInDir(x, y, dir);
                    const uint8_t bit = 1 << dir;
                    if (!cell.has_value()) {
                        closeMask |= bit;
                        continue;
                    }
                    if (cell.value() == '.') continue;
                    if (cell.value() == '#') {
                        closeMask |= bit;
                        continue;
                    }
                    int oppositeDir = (dir + 2) % 4;
                    if (openMaskRev.at(cell.value()) & (1 << oppositeDir)) {
                        openMask |= bit;
                        wireDir = dir;
                        wireX = x;
                        wireY = y;
                        map.moveInDir(wireX, wireY, dir);
                        int segment = segments.get(wireX, wireY);
                        wireClusters.push_back(clusterIDs.at(segment));
                    } else {
                        closeMask |= bit;
                    }
                }
                auto it = openMaskEls.find(openMask);
                if (it != openMaskEls.end()) {
                    map.set(x, y, it->second);
                    connectTile(x, y, wireClusters);
                    changed = true;
                    return;
                }
                it = closeMaskEls.find(closeMask);
                if (it != closeMaskEls.end()) {
                    map.set(x, y, it->second);
                    connectTile(x, y, wireClusters);
                    changed = true;
                    return;
                }
                if (openMask > 0) {
                    std::vector<char> options{};
                    for (int dir = 0; dir < 4; dir++) {
                        int opposite = (dir + 2) % 4;
                        if (dir == wireDir) continue;
                        if (!!(closeMask & (1 << dir))) continue;
                        int nx = x;
                        int ny = y;
                        map.moveInDir(nx, ny, dir);
                        bool loops = false;
                        for (int ndir = 0; ndir < 4; ndir++) {
                            if (ndir == opposite) continue;
                            auto check = map.getInDir(nx, ny, ndir);
                            if (!check.has_value()) continue;
                            if (check.value() == '.' || check.value() == '#') continue;
                            auto nOppositeDir = (ndir + 2) % 4;
                            if (openMaskRev.at(check.value()) & (1 << nOppositeDir)) {
                                int n1x = nx, n1y = ny;
                                map.moveInDir(n1x, n1y, ndir);
                                if (clusterIDs.at(segments.get(n1x, n1y)) == wireClusters.at(0)) {
                                    loops = true;
                                    break;
                                }
                            }
                        }
                        if (loops) continue;
                        options.push_back(openMaskEls.at((1 << wireDir) | (1 << dir)));
                    }
                    if (options.size() == 1) {
                        map.set(x, y, options.at(0));
                        connectTile(x, y, wireClusters);
                        changed = true;
                        return;
                    }
                }
            });
        } while (changed);
        map.print(DefaultConvert<char>());
        long long res = 0;
        map.foreachCoord([&res](int x, int y) {
            res += getCost(map.get(x, y), x, y);
        });
        std::cout << res << std::endl;
    }
};

//-------------- NOTES AREA ----------------
/*

*/
