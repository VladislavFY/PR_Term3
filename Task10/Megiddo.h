#ifndef MEGIDDO_H
#define MEGIDDO_H

#include <vector>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <random>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>


#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
// Number of points at which the solver switches to direct enumeration.
// Can also be changed at compile time: -DBRUTE_FORCE_LIMIT=20
#ifndef BRUTE_FORCE_LIMIT
#define BRUTE_FORCE_LIMIT 64
#endif

#if BRUTE_FORCE_LIMIT < 3
#error BRUTE_FORCE_LIMIT must be at least 3
#endif

struct Point
{
    long double x;
    long double y;
};

struct Circle
{
    Point center;
    long double radius2;
};

struct SolverStats
{
    int iterations;
    bool used_fallback;
    int points_left;
};

class Megiddo
{
private:
    SolverStats m_stats;

public:
    Megiddo();
    Circle solve(const std::vector<Point> &points);
    SolverStats getStats() const;
};

#endif
