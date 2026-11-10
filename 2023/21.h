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

//Elf walking N distance in an infinite garden
struct Task
{
	static inline DynamicGrid<char> grid;
	static void run() {

		std::ifstream inputStream("2023/21.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}

		grid.fillFromStream(inputStream, DefaultConvert<char>());
		inputStream.close();

		ivec2 start;
		grid.foreachCoord([&](int x, int y) {
			if (grid.get(x,y) == 'S')
				start = {x,y};
		});
		int cnt = 0;

		int max = 0;
		auto wMap = grid.dijkstra(start.x, start.y, [](char ch){return 1;}, [](char ch){return ch == '#';});
		wMap.foreachCoord([&](int x, int y) {
			if ((wMap.get(x,y) & 1) == 0 && wMap.get(x,y) <= 64)
				cnt++;
			if (wMap.get(x,y) != INT_MAX)
				max = std::max(wMap.get(x,y), max);
		});
		std::cout << max << std::endl;
		std::cout << cnt << std::endl;
	}
	static void runPart2() {
		static const int steps = 26501365;
		int width = grid.getWidth();
		int height = grid.getHeight();
		ivec2 start = {width / 2, height / 2};
		int evenPerTile = 0;
		int oddPerTile = 0;
		int fullDist = (steps - width + 1)/width;
		long long evenTiles = (fullDist & ~1) + 1;
		long long oddTiles = ((fullDist + 1) & ~1);
		oddTiles *= oddTiles;
		evenTiles *= evenTiles;

		auto wMap = grid.dijkstra(start.x, start.y, [](char ch){return 1;}, [](char ch){return ch == '#';});
		wMap.foreachCoord([&](int x, int y) {
			if (wMap.get(x,y) == INT_MAX || wMap.get(x,y) == -1)
				return;
			if (wMap.get(x,y) % 2 == 1) oddPerTile++;
			else evenPerTile++;
		});

		long long cnt = 0;
		cnt += evenTiles * ((steps & 1) == 0 ? evenPerTile : oddPerTile);
		cnt += oddTiles * ((steps & 1) == 0 ? oddPerTile : evenPerTile);

		std::array<std::vector<int>, 8> cornerMaps{};
		const std::array<ivec2, 8> cornerCoords{{
			{0,0},
			{width/2, 0},
			{width-1, 0},
			{0, height/2},
			{width-1, height/2},
			{0, height-1},
			{width/2, height-1},
			{width-1, height-1}
		}};

		for (int i=0; i<8; i++) {
			start = cornerCoords[i];
			wMap = grid.dijkstra(start.x, start.y, [](char ch){return 1;}, [](char ch){return ch == '#';});
			cornerMaps[i].resize(width * 2 - 1);
			wMap.foreachCoord([&](int x, int y) {
				int val = wMap.get(x,y);
				if (val == INT_MAX || val == -1) return;
				cornerMaps[i][val]++;
			});
			for (int j = 0; j<cornerMaps[i].size()-2; j++) {
				cornerMaps[i][j+2] += cornerMaps[i][j];
			}
		}
		int band1 = steps - (fullDist + 1) * width + (width-1);
		int band2 = steps - (fullDist + 2) * height + (height-1);
		int cornerBand1 = steps - (fullDist + 1) * width + width/2;
		int cornerBand2 = steps - (fullDist + 2) * width + width/2;

		long long diag1 = 0;
		long long diag2 = 0;
		diag1 += cornerMaps[0][band1];
		diag1 += cornerMaps[2][band1];
		diag1 += cornerMaps[5][band1];
		diag1 += cornerMaps[7][band1];

		diag2 += cornerMaps[0][band2];
		diag2 += cornerMaps[2][band2];
		diag2 += cornerMaps[5][band2];
		diag2 += cornerMaps[7][band2];

		long long corner = 0;
		corner+=cornerMaps[1][cornerBand1];
		corner+=cornerMaps[3][cornerBand1];
		corner+=cornerMaps[4][cornerBand1];
		corner+=cornerMaps[6][cornerBand1];

		if (cornerBand2 >= 0) {
			corner+=cornerMaps[1][band2];
			corner+=cornerMaps[3][band2];
			corner+=cornerMaps[4][band2];
			corner+=cornerMaps[6][band2];
		}

		cnt += diag1 * fullDist + diag2 * (fullDist + 1) + corner;

		std::cout << band1 << std::endl;
		std::cout << band2 << std::endl;
		std::cout << cornerBand1 << std::endl;
		std::cout << cornerBand2 << std::endl;
		std::cout << cnt << std::endl;
		//702034716942283 high
		//702034716927154 high
	}
};

//-------------- NOTES AREA ----------------
/*

looking at the row and column with the start and edges we can notice they are empty
therefore we can reach each map corner in the fastest possible time being exactly w/2 + h/2 because S is in the very center
we can then easily calculate distance needed to get to other map as distance from the center of the starting tile
to either of the 8 points: 4 corners, 4 centers of the edges (if on the same x or y axis from start tile). All 8 are reachable in the fastest time possible
Since we need exactly morbillion steps to make, the resulting covered rhombus will only partially overlap some tiles

So the best way is to precalculate everything. Run dijkstra on all starting nodes and keep track of every layer
and create a map of how many tiles would be covered given we have N steps remaining. For fully covered tiles save only 2 values: even and odd tiles
because the parity changes between the tiles because the field dimensions are odd.

Taking into account that w = h, w is odd, maximum distance from center to any tile is (w - 1) which is at corner
A tile is fully covered if
total <= (w - 1) + n * w

n = (total - w + 1)/w

where n is manh distance between dst tile and start tile
we have a total of 4 * n(n+1)/2 + 1 = 2n^2 + 2n + 1 tiles
where there are (n/2 * 2 + 1 ) ^ 2 even tiles and ((n+1)/2 * 2)^2 odd tiles

nDist 3:
...X...
..X0X..
.X0X0X.
X0X0X0X
.X0X0X.
..X0X..
...X...

then we only have 2 more outer layers that we need to cover manually from the cached 8 registries
1 layer has 3 corners covered and 2 has only 1
 |    /
 |  2/
 |  /
-+-/--+
 |/
 /  1
/|

on x=0 or y=0 we have a similar case

  |
  | /
--+/--
  /
2<| 1
  \
--+\--
  | \
  |

first outer layer has 1 tile per each edge + n tiles per each corner
second outer layer has 1 tile per each edge + n + 1 tiles per each corner

*/