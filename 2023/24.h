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
#include "utils.h"
#include "vec.h"
//this requires Eigen to be built!! use add_subdirectory(deps/eigen-5.0.1) if on CMake
#include "deps/eigen-5.0.1/Eigen/Eigen"

//2D intersecting trajectories and 4D line intersections

struct Task
{
	struct Fraction {
		long long whole = 1;
		long long numerator = 0;
		long long denominator = 1;
		Fraction(long long n, long long d) : whole(n / d), numerator(n % d), denominator(d) {
			simplify();
		}
		void simplify() {
			long long gcd = Utils::gcd<long long>(numerator, denominator);

			if (denominator < 0) {
				denominator = -denominator;
				numerator = -numerator;
			}
			whole += numerator / denominator;
			numerator %= denominator;

			if (numerator < 0 && whole > 0) {
				whole--;
				numerator = denominator + numerator;
			}
			if (numerator > 0 && whole < 0) {
				whole++;
				numerator = numerator - denominator;
			}

			numerator /= gcd;
			denominator /= gcd;
		};
		double value() {
			return (double)numerator / (double)denominator + (double)whole;
		}
		bool positive() {
			if (whole != 0) return whole >= 0;
			if (numerator == 0) return true;
			return (numerator < 0) == (denominator < 0);
		}
		bool negative() {
			if (whole != 0) return whole < 0;
			if (numerator == 0) return false;
			return (numerator < 0) != (denominator < 0);
		}
		bool valid() {
			return denominator != 0;
		}
		Fraction operator *(const long long& other) {
			Fraction result = *this;
			result.numerator *= other;
			result.whole *= other;
			result.simplify();
			return result;
		}
		Fraction operator +(const long long& other) {
			Fraction result = *this;
			result.whole += other;
			result.simplify();
			return result;
		}
		bool operator==(const Fraction & other) const {
			return numerator * other.denominator == denominator * other.numerator && whole == other.whole;
		}
		bool operator <(const long long & other) const {
			if (whole != other) return whole < other;
			return numerator < 0;
		}
		bool operator >(const long long & other) const {
			if (whole != other) return whole > other;
			return numerator > 0;
		}
		bool operator <=(const long long & other) const {
			return !(*this > other);
		}
		bool operator >=(const long long & other) const {
			return !(*this < other);
		}
		bool operator <(const Fraction & other) const {
			if (whole != other.whole) return whole < other.whole;
			return other.denominator * numerator < denominator * other.numerator;
		}
		bool operator >(const Fraction & other) const {
			if (whole != other.whole) return whole < other.whole;
			return other.denominator * numerator > denominator * other.numerator;
		}
		bool operator <=(const Fraction & other) const {
			return !(*this > other);
		}
		bool operator >=(const Fraction & other) const {
			return !(*this < other);
		}
	};
	struct Hailstone {
		llvec3 pos;
		llvec3 vel;
		[[nodiscard]] llvec3 crossPV() const {
			return llvec3{
				pos.y * vel.z - pos.z * vel.y,
				pos.z * vel.x - pos.x * vel.z,
				pos.x * vel.y - pos.y * vel.x,
			};
		}
		bool overlapPath2D(const Hailstone& other, Fraction& fac1, Fraction& fac2) const {
			llvec3 dp = pos - other.pos;
			long long denom = other.vel.x * (-vel.y) - other.vel.y * (-vel.x);
			long long t1det = other.vel.x * dp.y - other.vel.y * dp.x;
			long long t2det = dp.x * (-vel.y) - dp.y * (-vel.x);
			if (denom == 0) return false;
			fac1 = Fraction(t1det, denom);
			fac2 = Fraction(t2det, denom);
			return true;
		}
	};
	static inline std::vector<Hailstone> hailstones;

	static constexpr long long min = 200000000000000;
	static constexpr long long max = 400000000000000;
	static void run() {

		std::ifstream inputStream("2023/24.txt");

		if (!inputStream.is_open()) {
			std::cerr << "Failed to open file!\n";
			return;
		}
		std::string line;
		while (std::getline(inputStream, line))
		{
			Hailstone hs;
			std::stringstream ss(line);
			ss >> hs.pos.x;
			ss.ignore(1);
			ss >> hs.pos.y;
			ss.ignore(1);
			ss >> hs.pos.z;
			ss.ignore(3);
			ss >> hs.vel.x;
			ss.ignore(1);
			ss >> hs.vel.y;
			ss.ignore(1);
			ss >> hs.vel.z;
			hailstones.push_back(hs);
		}
		inputStream.close();
		int cnt = 0;
		for (int i=0; i<hailstones.size()-1; i++) {
			auto& hs = hailstones[i];

			for (int j=i+1; j<hailstones.size(); j++) {
				Fraction fac1(0,1);
				Fraction fac2(0,1);
				if (hailstones[i].overlapPath2D(hailstones[j], fac1, fac2)) {
					Fraction x = fac1 * hs.vel.x + hs.pos.x;
					Fraction y = fac1 * hs.vel.y + hs.pos.y;
					if (x >= min && x <= max && y >= min && y <= max && fac1 >= 0 && fac2 >= 0) {
						cnt++;
					}
				}
			}
		}
		std::cout << cnt << std::endl;
	}

	static void runPart2() {
		Eigen::Matrix<long long, 6, 6> matrix;
		Eigen::Matrix<long long, 6, 1> vec;
		//pick any 3 (that are not parallel)
		auto& hs1 = hailstones[3];
		auto& hs2 = hailstones[4];
		auto& hs3 = hailstones[5];

		auto dp21 = hs2.pos - hs1.pos;
		auto dv21 = hs2.vel - hs1.vel;
		auto dp31 = hs3.pos - hs1.pos;
		auto dv31 = hs3.vel - hs1.vel;
		auto pv1 = hs1.crossPV();
		auto pv2 = hs2.crossPV();
		auto pv3 = hs3.crossPV();
		auto pv21 = pv2 - pv1;
		auto pv31 = pv3 - pv1;
		//pv2.x - pv1.x
		matrix <<
			0,			dv21.z,		-dv21.y,	0,			-dp21.z,	dp21.y,
			-dv21.z,	0,			dv21.x,		dp21.z,		0,			-dp21.x,
			dv21.y,		-dv21.x,	0,			-dp21.y,	dp21.x,		0,
			0,			dv31.z,		-dv31.y,	0,			-dp31.z,	dp31.y,
			-dv31.z,	0,			dv31.x,		dp31.z,		0,			-dp31.x,
			dv31.y,		-dv31.x,	0,			-dp31.y,	dp31.x,		0;

		vec <<
			pv21.x, pv21.y, pv21.z,
			pv31.x, pv31.y, pv31.z;
		Eigen::Matrix<double, 6, 6> doubleMat = matrix.cast<double>();
		Eigen::Matrix<double, 6, 1> doubleVec = vec.cast<double>();
		Eigen::FullPivLU<Eigen::Matrix<double, 6, 6>> lu(doubleMat);
		Eigen::Matrix<double, 6, 1> result = lu.solve(doubleVec);
		// std::cout << std::setprecision(17) << result << std::endl;

		//vel is small so we can use it, but pos might have precision issues,
		//so we use the og intersection method (read notes for more)
		llvec3 velx = {llround(result[3]), llround(result[4]), llround(result[5])};
		hs1.vel -= velx;
		hs2.vel -= velx;
		Fraction frac1(0, 1);
		Fraction frac2(0, 1);
		hs1.overlapPath2D(hs2, frac1, frac2);
		Fraction posxx = frac1 * hs1.vel.x + hs1.pos.x;
		Fraction posxy = frac1 * hs1.vel.y + hs1.pos.y;
		Fraction posxz = frac1 * hs1.vel.z + hs1.pos.z;
		posxx.simplify();
		posxy.simplify();
		posxz.simplify();
		hs1.vel += velx;
		hs2.vel += velx;
		// std::cout << posxx.whole << ", " << posxy.whole << ", " << posxz.whole << std::endl;
		std::cout << posxx.whole + posxy.whole + posxz.whole << std::endl;
	}
};

//-------------- NOTES AREA ----------------
/*

so the problem is a bit funky, we are going to solve it in space-time 4D space having time as 4th dimension
we have to find a line that intersects all other lines.

this is so horrible omg XD
after hours of calculations I can either solve in 4d using 9 equations or solve in 3d using 8 equations
3d sounds incomplete because for the solution you need 4 lines, there are luckily more
we can derive 4 intersection equations for each line as

X = [px, py, vx, vy]
(p_ix - x1)(x4 - v_iy) - (p_iy - x2)(x3 - v_ix) = 0
or (omitting indexing)

x2*x3 - x1*x4 + px*x4 + vy*x1 - vx*x2 - py*x3 + py*vx - px*vy = 0
Newton-Raphson?
Plucker coordinates?
can I use the fact that we are in integer space?

I guess time to solve a 6x6 matrix? (foreshadowing)
tho I cannot use plummer in 3d aaaaaa
maybe smart iterative approach like some kind of gradient descent?

okay technically I needa find such integer velocity v that when applied to all other hailstones
they will all overlap at some point p which is exactly what we are looking for and as discussed before
3 lines must be enough
So we are looking for such vx that pi - vx*t + vi*t = const for all lines
We know xy plane overlaps of all points so moving overlaps by t * (-vx_xy) will give the required result
and then all correct this with z component
we can rule out the velocities that cause stones to drift apart

technically then
p1 + (v1 - vx) t = px
if we take 3 lines we have 6 equations with 6 vars t1 t2 t3 vx vy vz
3 for line 1 vs line 2 and 3 for line 1 vs line 3

vx = (p1 - p2 + v1t1 - v2t2)/(t1 - t2) = (p1 - p3 + v1t1 - v3t3)/(t1 - t3)
it is 3 equations but I still need a solver for that uhhh

what if
(p - pi)x(v - vi) = 0
p x v - p x vi - pi x v + pi x vi
subtracting 2 eqs we get

p1 x v1 - p x v1 - p1 x v = p2 x v2 - p x v2 - p2 x v
p1y*v1z - p1z*v1y - py*v1z + pz*v1y - p1y*vz + p1z*vy = p2y*v2z - p2z*v2y - py*v2z + pz*v2y - p2y*vz + p2z*vy
p1x*v1y - p1y*v1x - px*v1y + py*v1x - p1x*vy + p1y*vx = p2x*v2y - p2y*v2x - px*v2y + py*v2x - p2x*vy + p2y*vx
p1z*v1x - p1x*v1z - pz*v1x + px*v1z - p1z*vx + p1x*vz = p2z*v2x - p2x*v2z - pz*v2x + px*v2z - p2z*vx + p2x*vz

0px +			(v2z - v1z)py + (v1y - v2y)pz + 0vx +			(p1z - p2z)vy + (p2y - p1y)vz = p2y*v2z - p2z*v2y - p1y*v1z + p1z*v1y
(v1z - v2z)px + 0py +			(v2x - v1x)pz + (p2z - p1z)vx + 0y +			(p1x - p2x)vz = p2z*v2x - p2x*v2z - p1z*v1x + p1x*v1z
(v2y - v1y)px + (v1x - v2x)py + 0pz +			(p1y - p2y)vx + (p2x - p1x)vy + 0z =			p2x*v2y - p2y*v2x - p1y*v1y + p1z*v1x
(same shit of 1 vs 3 idc)

uhh time to pull LU solver...

*/