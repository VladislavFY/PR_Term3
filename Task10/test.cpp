#include "Megiddo.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <random>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>

using Real = long double;

Real dist2(Point p, Point q)
{
    return (p.x - q.x) * (p.x - q.x) +
           (p.y - q.y) * (p.y - q.y);
}

bool covers(Circle c, const std::vector<Point> &p)
{
    for (Point a : p)
        if (dist2(a, c.center) > c.radius2 +
                                    1e-9L * (1 + c.radius2))
            return false;
    return true;
}

Circle reference(const std::vector<Point> &p)
{
    Circle best = {{0, 0}, 1e100L};
    auto check = [&](Circle circle)
    {
        if (circle.radius2 < best.radius2 && covers(circle, p)) best = circle;
    };
    for (std::size_t i = 0; i < p.size(); i++)
    {
        check({p[i], 0});
        for (std::size_t j = i + 1; j < p.size(); j++)
        {
            Point c = {(p[i].x + p[j].x) / 2,
                       (p[i].y + p[j].y) / 2};
            check({c, dist2(c, p[i])});
            for (std::size_t k = j + 1; k < p.size(); k++)
            {
                Point u = {p[j].x-p[i].x, p[j].y-p[i].y};
                Point v = {p[k].x-p[i].x, p[k].y-p[i].y};
                Real det = 2*(u.x*v.y-u.y*v.x);
                if (det==0) continue;
                Real u2=u.x*u.x+u.y*u.y, v2=v.x*v.x+v.y*v.y;
                Point center = {p[i].x+(v.y*u2-u.y*v2)/det,
                                p[i].y+(u.x*v2-v.x*u2)/det};
                check({center, dist2(center, p[i])});
            }
        }
    }
    return best;
}

Circle referenceIncremental(const std::vector<Point> &p)
{
    Circle c = {p[0], 0.0L};
    auto pairCircle = [](Point a, Point b) -> Circle
    {
        Point mid = {(a.x + b.x)/2, (a.y + b.y)/2};
        return {mid, dist2(mid, a)};
    };

    for (std::size_t i = 1; i < p.size(); i++)
    {
        if (covers(c, {p[i]})) continue;
        c = {p[i], 0.0L};
        for (std::size_t j = 0; j < i; j++)
        {
            if (covers(c, {p[j]})) continue;
            c = pairCircle(p[i], p[j]);
            for (std::size_t k = 0; k < j; k++)
            {
                if (covers(c, {p[k]})) continue;
                Point u = {p[j].x-p[i].x,p[j].y-p[i].y};
                Point v = {p[k].x-p[i].x,p[k].y-p[i].y};
                Real determinant = 2 * (u.x*v.y-u.y*v.x);
                if (determinant != 0)
                {
                    Real u2 = u.x*u.x+u.y*u.y;
                    Real v2 = v.x*v.x+v.y*v.y;
                    Point mid = {p[i].x + (v.y*u2-u.y*v2)/determinant,
                                 p[i].y + (u.x*v2-v.x*u2)/determinant};
                    c = {mid, dist2(mid,p[i])};
                }
                else
                {
                    c = {{0,0}, 1e100L};
                    Circle a = pairCircle(p[i],p[j]);
                    Circle b = pairCircle(p[i],p[k]);
                    Circle d = pairCircle(p[j],p[k]);
                    if(covers(a,{p[k]}) && a.radius2 < c.radius2) c = a;
                    if(covers(b,{p[j]}) && b.radius2 < c.radius2) c = b;
                    if(covers(d,{p[i]}) && d.radius2 < c.radius2) c = d;
                }
            }
        }
    }
    return c;
}

int runTests()
{
    std::mt19937 gen(1234567);
    std::uniform_int_distribution<int> pos(-300, 300);
    int tests = 0;
    int fallbacks = 0;

    for (int kind = 0; kind < 11; kind++)
    {
        for (int rep = 0; rep < 400; rep++)
        {
            int n = 1 + gen() % 240;
            std::vector<Point> p;
            p.reserve(n);
            for (int i = 0; i < n; i++)
            {
                Real x = pos(gen), y = pos(gen);
                if (kind == 1) y = 0;
                if (kind == 2) {x = i % 7; y = i % 7;}
                if (kind == 3) {x = 1; y = 1;}
                if (kind == 4) {x = i % 2 == 0 ? 5 : -5; y = i % 3 == 0 ? 2 : -2;}
                if (kind == 5) {x = static_cast<int>(i % 13) - 6; y = static_cast<int>(i % 7) - 3;}
                if (kind == 6) {x = 0; y = 0; if(i==0) x=100; if(i==1) x=-100;}
                if (kind == 7) {x = i; y = i*i/25;}
                if (kind == 8) {x = 100 * cosl(6.2831853071795864769L * i / n);
                                y = 100 * sinl(6.2831853071795864769L * i / n);}
                if (kind == 9) {x = 10000000.0L + x / 1000.0L;
                                y = -10000000.0L + y / 1000.0L;}
                if (kind == 10) {x = x * 1000000.0L;
                                 y = y * 1000000.0L;}
                p.push_back({x,y});
            }
            Megiddo solver;
            Circle answer = solver.solve(p);
            SolverStats stats = solver.getStats();
            if (stats.used_fallback) fallbacks++;
            if (!covers(answer, p))
            {
                std::cerr << "FAIL containment kind=" << kind <<
                           " rep=" << rep << " n=" << n << "\n";
                return 1;
            }
            {
                Circle expected = referenceIncremental(p);
                if (!covers(expected, p))
                {
                    std::cerr << "FAIL independent reference containment kind="
                              << kind << " n=" << n << "\n";
                    return 1;
                }
                if (std::fabs(answer.radius2-expected.radius2) >
                    1e-7L*(1+expected.radius2))
                {
                    std::cerr << "FAIL independent reference kind=" << kind <<
                               " rep=" << rep << " n=" << n <<
                               " got=" << static_cast<double>(answer.radius2) <<
                               " expected=" << static_cast<double>(expected.radius2) << "\n";
                    return 1;
                }
            }
            if (n <= 24)
            {
                Circle expected = reference(p);
                if (std::fabs(answer.radius2-expected.radius2) >
                    1e-7L*(1+expected.radius2))
                {
                    std::cerr << "FAIL optimality kind=" << kind <<
                               " rep=" << rep << " n=" << n <<
                               " got=" << static_cast<double>(answer.radius2) <<
                               " expected=" << static_cast<double>(expected.radius2) << "\n";
                    for(Point q: p) std::cerr << "p=(" << std::setprecision(20) << static_cast<double>(q.x) << "," << static_cast<double>(q.y) << ")\n";
                    std::cerr << "our c=(" << static_cast<double>(answer.center.x) << "," << static_cast<double>(answer.center.y) << ") expected c=(" << static_cast<double>(expected.center.x) << "," << static_cast<double>(expected.center.y) << ")\n";
                    return 1;
                }
            }
            tests++;
        }
    }
    std::cout << "Tests passed: " << tests << ", fallbacks: " << fallbacks << '\n';
    return 0;
}

// Interactive input and menu.

#define MAX_POINTS 200000
#define MAX_COORDINATE 1000000000.0L

bool readInteger(const std::string &line, int &value)
{
    std::istringstream in(line);
    long long number;
    std::string extra;

    if (!(in >> number) || (in >> extra))
        return false;
    if (number < -2147483647LL || number > 2147483647LL)
        return false;

    value = static_cast<int>(number);
    return true;
}

bool readPoint(const std::string &line, Point &point)
{
    std::istringstream in(line);
    std::string extra;
    long double x, y;

    if (!(in >> x >> y) || (in >> extra))
        return false;
    if (!std::isfinite(x) || !std::isfinite(y))
        return false;
    if (std::fabs(x) > MAX_COORDINATE ||
        std::fabs(y) > MAX_COORDINATE)
        return false;

    point = {x, y};
    return true;
}

bool readCount(int &n)
{
    std::string line;
    if (!std::getline(std::cin, line))
        return false;
    if (!readInteger(line, n) || n < 1 || n > MAX_POINTS)
    {
        std::cout << "Error: number of points must be from 1 to "
                  << MAX_POINTS << ".\n";
        return false;
    }
    return true;
}

bool fromFile(std::vector<Point> &points)
{
    std::ifstream file("points.txt");
    if (!file.is_open())
    {
        std::cout << "Error: cannot open points.txt.\n";
        return false;
    }

    std::string line;
    int n;
    if (!std::getline(file, line) ||
        !readInteger(line, n) || n < 1 || n > MAX_POINTS)
    {
        std::cout << "Error in points.txt: invalid point count on line 1.\n";
        return false;
    }

    points.clear();
    points.reserve(n);
    for (int i = 0; i < n; i++)
    {
        Point p;
        if (!std::getline(file, line) || !readPoint(line, p))
        {
            std::cout << "Error in points.txt: invalid point on line "
                      << i + 2 << ".\n";
            points.clear();
            return false;
        }
        points.push_back(p);
    }

    while (std::getline(file, line))
    {
        if (line.find_first_not_of(" \t\r\n") != std::string::npos)
        {
            std::cout << "Error in points.txt: extra data after last point.\n";
            points.clear();
            return false;
        }
    }
    if (file.bad())
    {
        std::cout << "Error: failed reading points.txt.\n";
        points.clear();
        return false;
    }
    return true;
}

bool fromTerminal(std::vector<Point> &points)
{
    int n;
    std::cout << "Number of points: ";
    if (!readCount(n))
        return false;

    points.clear();
    points.reserve(n);
    std::string line;
    for (int i = 0; i < n; i++)
    {
        Point p;
        std::cout << "Point " << i + 1 << " (x y): ";
        if (!std::getline(std::cin, line))
        {
            std::cout << "Error: input ended early.\n";
            points.clear();
            return false;
        }
        if (!readPoint(line, p))
        {
            std::cout << "Error: invalid coordinates for point "
                      << i + 1 << ".\n";
            points.clear();
            return false;
        }
        points.push_back(p);
    }
    return true;
}

bool generatePoints(std::vector<Point> &points)
{
    int n;
    std::cout << "Number of points: ";
    if (!readCount(n))
        return false;

    std::random_device device;
    std::mt19937 generator(device());
    std::uniform_int_distribution<int> coordinates(-1000, 1000);

    points.clear();
    points.reserve(n);
    for (int i = 0; i < n; i++)
        points.push_back({static_cast<long double>(coordinates(generator)),
                          static_cast<long double>(coordinates(generator))});
    return true;
}

int runMenu()
{
    std::vector<Point> points;
    std::string line;

    while (true)
    {
        std::cout << "\n0 - Exit\n"
                  << "1 - Read from file (points.txt)\n"
                  << "2 - Read from terminal\n"
                  << "3 - Generate random points\n"
                  << "Choose mode: ";

        if (!std::getline(std::cin, line))
            break;

        int mode;
        if (!readInteger(line, mode) || mode < 0 || mode > 3)
        {
            std::cout << "Error: choose 0, 1, 2 or 3.\n";
            continue;
        }
        if (mode == 0)
            break;

        bool ok = false;
        if (mode == 1) ok = fromFile(points);
        if (mode == 2) ok = fromTerminal(points);
        if (mode == 3) ok = generatePoints(points);
        if (!ok) continue;

        try
        {
            Megiddo solver;
            Circle result = solver.solve(points);
            SolverStats stats = solver.getStats();
            std::cout << std::setprecision(15);
            std::cout << "\nPoints: " << points.size() << '\n';
            std::cout << "Center: (" << result.center.x << ", "
                      << result.center.y << ")\n";
            std::cout << "Radius: " << std::sqrt(result.radius2) << '\n';
            std::cout << "Prune iterations: " << stats.iterations << '\n';
            std::cout << "Points after pruning: " << stats.points_left << '\n';
            if (stats.used_fallback)
                std::cout << "Warning: numerical fallback used; "
                             "worst-case O(n) guarantee does not apply.\n";
        }
        catch (const std::exception &e)
        {
            std::cout << "Calculation error: " << e.what() << '\n';
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc == 2 && std::string(argv[1]) == "--test")
        return runTests();
    if (argc != 1)
    {
        std::cout << "Usage: ./a.out [--test]\n";
        return 1;
    }
    return runMenu();
}
