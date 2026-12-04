#include "Megiddo.h"

namespace
{
    typedef long double Real;

    const Real INF = std::numeric_limits<Real>::infinity();
    const Real PI = acosl(-1.0L);
    const Real TOL = 2e-16L;

    Point add(const Point &a, const Point &b)
    {
        return {a.x + b.x, a.y + b.y};
    }

    Point sub(const Point &a, const Point &b)
    {
        return {a.x - b.x, a.y - b.y};
    }

    Point mul(const Point &p, Real a)
    {
        return {p.x * a, p.y * a};
    }

    Real dot(const Point &a, const Point &b)
    {
        return a.x * b.x + a.y * b.y;
    }

    Real cross(const Point &a, const Point &b)
    {
        return a.x * b.y - a.y * b.x;
    }

    Real distance2(const Point &a, const Point &b)
    {
        Point d = sub(a, b);
        return dot(d, d);
    }

    bool equal(Real a, Real b)
    {
        return fabsl(a - b) <= TOL * (1.0L + std::max(fabsl(a), fabsl(b)));
    }

    bool inside(const Circle &c, const Point &p)
    {
        return distance2(c.center, p) <= c.radius2 + 1e-13L * (1.0L + c.radius2);
    }

    Circle fromOne(const Point &a)
    {
        return {a, 0.0L};
    }

    Circle fromTwo(const Point &a, const Point &b)
    {
        Point center = mul(add(a, b), 0.5L);
        return {center, distance2(center, a)};
    }

    bool fromThree(const Point &a, const Point &b, const Point &c,
                   Circle &answer)
    {
        Point u = sub(b, a);
        Point v = sub(c, a);
        Real determinant = 2.0L * cross(u, v);
        if (determinant == 0.0L)
            return false;

        Real u2 = dot(u, u);
        Real v2 = dot(v, v);
        Point offset = {(v.y * u2 - u.y * v2) / determinant,
                        (u.x * v2 - v.x * u2) / determinant};
        Point center = add(a, offset);
        answer = {center, distance2(center, a)};
        return std::isfinite(answer.radius2);
    }

    // Direct enumeration is called only on a small, fixed number of points.
    void considerCircle(const Circle &candidate,
                        const std::vector<Point> &points, Circle &best)
    {
        if (candidate.radius2 >= best.radius2)
            return;
        for (const Point &p : points)
            if (!inside(candidate, p))
                return;
        best = candidate;
    }

    // Direct enumeration is called only on a small, fixed number of points.
    Circle bruteForce(const std::vector<Point> &points)
    {
        if (points.empty())
            throw std::runtime_error("No points");

        Circle best = {points[0], INF};
        const int n = static_cast<int>(points.size());

        for (int i = 0; i < n; i++)
            considerCircle(fromOne(points[i]), points, best);

        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                considerCircle(fromTwo(points[i], points[j]), points, best);

        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                for (int k = j + 1; k < n; k++)
                {
                    Circle c;
                    if (fromThree(points[i], points[j], points[k], c))
                        considerCircle(c, points, best);
                }

        if (!std::isfinite(best.radius2))
            throw std::runtime_error("Could not construct an enclosing circle");
        return best;
    }

    // Deterministic selection: BFPRT / median of medians.
    template<class T>
    T selectKth(std::vector<T> &values, int first, int last, int k)
    {
        while (true)
        {
            int n = last - first + 1;
            if (n <= 5)
            {
                for (int i = first + 1; i <= last; i++)
                {
                    T value = values[i];
                    int j = i;
                    while (j > first && values[j - 1] > value)
                    {
                        values[j] = values[j - 1];
                        j--;
                    }
                    values[j] = value;
                }
                return values[k];
            }

            int groups = 0;
            for (int start = first; start <= last; start += 5)
            {
                int end = std::min(start + 4, last);
                for (int i = start + 1; i <= end; i++)
                {
                    T value = values[i];
                    int j = i;
                    while (j > start && values[j - 1] > value)
                    {
                        values[j] = values[j - 1];
                        j--;
                    }
                    values[j] = value;
                }
                int middle = start + (end - start) / 2;
                std::swap(values[first + groups], values[middle]);
                groups++;
            }

            T pivot = selectKth(values, first, first + groups - 1,
                                   first + groups / 2);
            int low = first;
            int i = first;
            int high = last;
            while (i <= high)
            {
                if (values[i] < pivot)
                {
                    std::swap(values[i], values[low]);
                    i++;
                    low++;
                }
                else if (values[i] > pivot)
                {
                    std::swap(values[i], values[high]);
                    high--;
                }
                else
                    i++;
            }

            if (k < low)
                last = low - 1;
            else if (k > high)
                first = high + 1;
            else
                return pivot;
        }
    }
    
    template<class T>
    T median(std::vector<T> values)
    {
        if (values.empty())
            throw std::runtime_error("Cannot take median of empty array");
        return selectKth(values, 0, static_cast<int>(values.size()) - 1,
                         static_cast<int>((values.size() - 1) / 2));
    }

    struct LineResult
    {
        Point center;
        int side;   // -1, 0, +1, relative to normal vector
    };

    // Candidate for one-dimensional prune-and-search on a line.
    struct PairBreak
    {
        int i;
        int j;
        Real t;
        Real ui;
        Real uj;
    };

    // The center is c = along*t + normal*offset (unit orthogonal vectors).
    Real constrainedCoordinate(std::vector<Point> active,
                               const Point &along, const Point &normal,
                               Real offset)
    {
        Real low = -INF;
        Real high = INF;

        while (static_cast<int>(active.size()) > BRUTE_FORCE_LIMIT)
        {
            int n = static_cast<int>(active.size());
            std::vector<char> removed(n, 0);
            std::vector<PairBreak> pairs;
            std::vector<Real> breakpoints;
            pairs.reserve(n / 2);
            breakpoints.reserve(n / 2);

            for (int i = 0; i + 1 < n; i += 2)
            {
                int j = i + 1;
                Real ui = dot(active[i], along);
                Real uj = dot(active[j], along);
                Real vi = dot(active[i], normal) - offset;
                Real vj = dot(active[j], normal) - offset;

                if (ui == uj)
                {
                    removed[vi * vi < vj * vj ? i : j] = 1;
                    continue;
                }

                Real t = (ui + uj) / 2.0L +
                         (vi * vi - vj * vj) / (2.0L * (ui - uj));
                if (!std::isfinite(t))
                    throw std::runtime_error("Numerical error in line constraint");

                if (t <= low)
                    removed[ui > uj ? i : j] = 1;
                else if (t >= high)
                    removed[ui < uj ? i : j] = 1;
                else
                {
                    pairs.push_back({i, j, t, ui, uj});
                    breakpoints.push_back(t);
                }
            }

            if (!breakpoints.empty())
            {
                Real t = median(breakpoints);
                Point center = add(mul(along, t), mul(normal, offset));
                Real farthest = -1.0L;
                for (int i = 0; i < n; i++)
                    farthest = std::max(farthest, distance2(center, active[i]));

                Real min_u = INF;
                Real max_u = -INF;
                for (int i = 0; i < n; i++)
                    if (equal(distance2(center, active[i]), farthest))
                    {
                        Real u = dot(active[i], along);
                        min_u = std::min(min_u, u);
                        max_u = std::max(max_u, u);
                    }

                int side = 0;
                if (min_u > t && !equal(min_u, t))
                    side = 1;
                else if (max_u < t && !equal(max_u, t))
                    side = -1;
                else
                    return t;

                if (side > 0)
                    low = std::max(low, t);
                else
                    high = std::min(high, t);

                for (const PairBreak &p : pairs)
                {
                    if (side > 0 && p.t <= t)
                        removed[p.ui > p.uj ? p.i : p.j] = 1;
                    if (side < 0 && p.t >= t)
                        removed[p.ui < p.uj ? p.i : p.j] = 1;
                }
            }

            std::vector<Point> reduced;
            reduced.reserve(n);
            for (int i = 0; i < n; i++)
                if (!removed[i])
                    reduced.push_back(active[i]);

            if (reduced.size() == active.size())
                throw std::runtime_error("One-dimensional pruning stalled");
            active.swap(reduced);
        }

        // Exhaustive solution of the reduced 1D minimax problem.
        std::vector<Real> candidates;
        candidates.reserve(active.size() * active.size() / 2 + active.size() + 2);
        if (std::isfinite(low)) candidates.push_back(low);
        if (std::isfinite(high)) candidates.push_back(high);

        for (std::size_t i = 0; i < active.size(); i++)
        {
            Real ui = dot(active[i], along);
            if (ui < low) ui = low;
            if (ui > high) ui = high;
            candidates.push_back(ui);

            for (std::size_t j = i + 1; j < active.size(); j++)
            {
                Real uj = dot(active[j], along);
                Real vi = dot(active[i], normal) - offset;
                Real vj = dot(active[j], normal) - offset;
                Real raw_ui = dot(active[i], along);
                if (raw_ui == uj) continue;
                Real t = (raw_ui + uj) / 2.0L +
                         (vi * vi - vj * vj) / (2.0L * (raw_ui - uj));
                if (t < low) t = low;
                if (t > high) t = high;
                if (std::isfinite(t)) candidates.push_back(t);
            }
        }

        Real best_value = INF;
        Real best_t = 0.0L;
        for (Real t : candidates)
        {
            Point center = add(mul(along, t), mul(normal, offset));
            Real worst = 0.0L;
            for (const Point &p : active)
                worst = std::max(worst, distance2(center, p));
            if (worst < best_value)
            {
                best_value = worst;
                best_t = t;
            }
        }
        return best_t;
    }

    LineResult constrainedOracle(const std::vector<Point> &points,
                                 const Point &along, const Point &normal,
                                 Real offset)
    {
        Real t = constrainedCoordinate(points, along, normal, offset);
        Point center = add(mul(along, t), mul(normal, offset));
        Real farthest = -1.0L;
        for (const Point &p : points)
            farthest = std::max(farthest, distance2(p, center));

        Real min_left = INF, max_left = -INF;
        Real min_right = INF, max_right = -INF;
        bool has_left = false, has_right = false;
        bool above = false, below = false;

        for (const Point &p : points)
        {
            if (!equal(distance2(p, center), farthest))
                continue;
            Real du = dot(sub(p, center), along);
            Real dv = dot(sub(p, center), normal);
            if (fabsl(du) <= 2e-15L *
                (1.0L + fabsl(t) + fabsl(dot(p, along))))
            {
                if (dv > 0.0L || equal(dv, 0.0L)) above = true;
                if (dv < 0.0L || equal(dv, 0.0L)) below = true;
            }
            else if (du < 0.0L)
            {
                Real slope = dv / du;
                min_left = std::min(min_left, slope);
                max_left = std::max(max_left, slope);
                has_left = true;
            }
            else
            {
                Real slope = dv / du;
                min_right = std::min(min_right, slope);
                max_right = std::max(max_right, slope);
                has_right = true;
            }
        }

        if (has_left && has_right)
        {
            if (max_right >= min_left || equal(max_right, min_left)) above = true;
            if (min_right <= max_left || equal(min_right, max_left)) below = true;
        }

        if (above && below) return {center, 0};
        if (above) return {center, 1};
        if (below) return {center, -1};

        // Should be unreachable for a true constrained minimum.
        throw std::runtime_error("Could not determine the half-plane of the center");
    }

    // The optimal unconstrained center is in the convex hull of P.
    // If a test line misses even the bounding interval of that hull,
    // its side can be determined without a constrained calculation.
    LineResult certifiedLineSide(const std::vector<Point> &points,
                                 const Point &along, const Point &normal,
                                 Real offset)
    {
        Real minimum = dot(points[0], normal);
        Real maximum = minimum;
        for (const Point &p : points)
        {
            Real projection = dot(p, normal);
            minimum = std::min(minimum, projection);
            maximum = std::max(maximum, projection);
        }
        if (offset < minimum) return {{0.0L, 0.0L}, 1};
        if (offset > maximum) return {{0.0L, 0.0L}, -1};
        return constrainedOracle(points, along, normal, offset);
    }

    struct Bisector
    {
        int i;
        int j;
        Real angle;
        Real slope;
        Real intercept;
    };

    struct BisectorPair
    {
        int first;
        int second;
        bool parallel;
        Real u;
        Real v;
    };

    // Intersect the bounding rectangle with a half-plane.
    // The MEC center always lies inside the bounding rectangle of the points.
    // Therefore dominance need only be checked on this bounded polygon.
    std::vector<Point> clipPolygon(const std::vector<Point> &polygon,
                                   const Point &axis, Real value, int side)
    {
        std::vector<Point> clipped;
        if (polygon.empty()) return clipped;
        const Real margin = 1e-16L * (1.0L + fabsl(value));
        for (std::size_t i = 0; i < polygon.size(); i++)
        {
            Point a = polygon[i];
            Point b = polygon[(i + 1) % polygon.size()];
            Real da = side * (dot(a, axis) - value) + margin;
            Real db = side * (dot(b, axis) - value) + margin;
            bool ia = da >= 0.0L;
            bool ib = db >= 0.0L;

            if (ia && ib)
                clipped.push_back(b);
            else if (ia && !ib)
            {
                Real t = da / (da - db);
                clipped.push_back(add(a, mul(sub(b, a), t)));
            }
            else if (!ia && ib)
            {
                Real t = da / (da - db);
                clipped.push_back(add(a, mul(sub(b, a), t)));
                clipped.push_back(b);
            }
        }
        return clipped;
    }

    std::vector<Point> boundingBox(const std::vector<Point> &points)
    {
        Real minx = points[0].x, maxx = points[0].x;
        Real miny = points[0].y, maxy = points[0].y;
        for (const Point &p : points)
        {
            minx = std::min(minx, p.x);
            maxx = std::max(maxx, p.x);
            miny = std::min(miny, p.y);
            maxy = std::max(maxy, p.y);
        }
        // Slight expansion protects against tiny roundoff at the boundary.
        Real margin = 1e-15L *
                    (1.0L + std::max({fabsl(minx), fabsl(maxx),
                                      fabsl(miny), fabsl(maxy)}));
        minx -= margin; maxx += margin;
        miny -= margin; maxy += margin;
        return {{minx,miny},{maxx,miny},{maxx,maxy},{minx,maxy}};
    }

    // Since the squared-distance difference is affine in the center,
    // checking every polygon vertex proves dominance on the whole polygon.
    int dominatedPoint(const Point &p, const Point &q,
                       const std::vector<Point> &polygon)
    {
        if (polygon.empty()) return -1;
        bool p_further = true;
        bool q_further = true;
        for (const Point &c : polygon)
        {
            Real delta = distance2(c, p) - distance2(c, q);
            Real error = TOL * (1.0L + distance2(c, p) + distance2(c, q));
            if (delta <= error) p_further = false;
            if (delta >= -error) q_further = false;
        }
        if (p_further) return 1; // q can be removed
        if (q_further) return 0; // p can be removed
        return -1;
    }

    // One deterministic Megiddo prune step. Returns true if it found
    // the optimal center directly on a separating line.
    bool prune(std::vector<Point> &points, Circle &result)
    {
        const int n = static_cast<int>(points.size());
        std::vector<char> removed(n, 0);
        std::vector<Bisector> bisectors;
        bisectors.reserve(n / 2);
        int bucket_count[4] = {0, 0, 0, 0};

        // Four direction buckets guarantee that a constant fraction
        // of bisectors have directions within the same 45-degree cone.
        for (int i = 0; i + 1 < n; i += 2)
        {
            const Point &p = points[i];
            const Point &q = points[i + 1];
            if (p.x == q.x && p.y == q.y)
            {
                removed[i + 1] = 1;
                continue;
            }
            Point direction = {-(q.y - p.y), q.x - p.x};
            Real angle = atan2l(direction.y, direction.x);
            if (angle < 0.0L) angle += PI;
            if (angle >= PI) angle -= PI;
            int bucket = static_cast<int>(angle / (PI / 4.0L));
            if (bucket > 3) bucket = 3;
            bucket_count[bucket]++;
            bisectors.push_back({i, i + 1, angle, 0.0L, 0.0L});
        }

        int selected_bucket = 0;
        for (int i = 1; i < 4; i++)
            if (bucket_count[i] > bucket_count[selected_bucket])
                selected_bucket = i;

        std::vector<int> selected;
        std::vector<Real> angles;
        for (int i = 0; i < static_cast<int>(bisectors.size()); i++)
        {
            int bucket = static_cast<int>(bisectors[i].angle / (PI / 4.0L));
            if (bucket > 3) bucket = 3;
            if (bucket == selected_bucket)
            {
                selected.push_back(i);
                angles.push_back(bisectors[i].angle);
            }
        }

        if (selected.size() < 2)
        {
            std::vector<Point> reduced;
            for (int i = 0; i < n; i++)
                if (!removed[i]) reduced.push_back(points[i]);
            if (reduced.size() == points.size())
                throw std::runtime_error("Not enough bisectors to prune");
            points.swap(reduced);
            return false;
        }

        Real angle = median(angles);
        Point U = {cosl(angle), sinl(angle)};
        Point V = {-sinl(angle), cosl(angle)};
        std::vector<int> lows;
        std::vector<int> highs;
        std::vector<int> ties;

        for (int index : selected)
        {
            Bisector &b = bisectors[index];
            Point delta = sub(points[b.j], points[b.i]);
            Real nu = dot(delta, U);
            Real nv = dot(delta, V);
            if (nv == 0.0L)
                throw std::runtime_error("Invalid bisector direction");
            b.slope = -nu / nv;
            b.intercept = (dot(points[b.j], points[b.j]) -
                           dot(points[b.i], points[b.i])) / (2.0L * nv);
            if (b.angle < angle) lows.push_back(index);
            else if (b.angle > angle) highs.push_back(index);
            else ties.push_back(index);
        }

        // Distribute bisectors parallel to U so that both groups are balanced.
        for (int index : ties)
        {
            if (lows.size() <= highs.size()) lows.push_back(index);
            else highs.push_back(index);
        }

        int groups = static_cast<int>(std::min(lows.size(), highs.size()));
        if (groups == 0)
            throw std::runtime_error("Bisector pairing could not be constructed");

        std::vector<BisectorPair> pairlines;
        std::vector<Real> heights;
        pairlines.reserve(groups);
        heights.reserve(groups);

        for (int i = 0; i < groups; i++)
        {
            const Bisector &lo = bisectors[lows[i]];
            const Bisector &hi = bisectors[highs[i]];
            if (lo.slope == hi.slope)
            {
                Real mid = (lo.intercept + hi.intercept) / 2.0L;
                pairlines.push_back({lows[i], highs[i], true, 0.0L, mid});
                heights.push_back(mid);
            }
            else
            {
                Real u = (hi.intercept - lo.intercept) /
                         (lo.slope - hi.slope);
                Real v = lo.slope * u + lo.intercept;
                if (!std::isfinite(u) || !std::isfinite(v))
                    throw std::runtime_error("Numerical error in bisector intersection");
                pairlines.push_back({lows[i], highs[i], false, u, v});
                heights.push_back(v);
            }
        }

        Real height = median(heights);
        LineResult horizontal = certifiedLineSide(points, U, V, height);
        if (horizontal.side == 0)
        {
            Real radius2 = 0.0L;
            for (const Point &p : points)
                radius2 = std::max(radius2, distance2(horizontal.center, p));
            result = {horizontal.center, radius2};
            return true;
        }

        std::vector<Real> x_cross;
        for (const BisectorPair &p : pairlines)
            if (!p.parallel && (p.v - height) * horizontal.side <= 0.0L)
                x_cross.push_back(p.u);

        std::vector<Point> feasible = boundingBox(points);
        feasible = clipPolygon(feasible, V, height, horizontal.side);

        if (!x_cross.empty())
        {
            Real x = median(x_cross);
            LineResult vertical = certifiedLineSide(points, V, U, x);
            if (vertical.side == 0)
            {
                Real radius2 = 0.0L;
                for (const Point &p : points)
                    radius2 = std::max(radius2, distance2(vertical.center, p));
                result = {vertical.center, radius2};
                return true;
            }
            feasible = clipPolygon(feasible, U, x, vertical.side);
        }

        // Check every original point pair.  A point is removed only if
        // it is never the farther one on the certified feasible region.
        for (int i = 0; i + 1 < n; i += 2)
        {
            if (removed[i] || removed[i + 1]) continue;
            int remove = dominatedPoint(points[i], points[i + 1], feasible);
            if (remove == 0) removed[i] = 1;
            if (remove == 1) removed[i + 1] = 1;
        }

        std::vector<Point> reduced;
        reduced.reserve(n);
        for (int i = 0; i < n; i++)
            if (!removed[i])
                reduced.push_back(points[i]);
        if (reduced.size() == points.size())
            throw std::runtime_error("Two-dimensional pruning stalled");
        points.swap(reduced);
        return false;
    }

    // A deterministic incremental solver used only as an explicit safety
    // fallback if the floating-point prune process cannot be certified.
    Circle incrementalFallback(const std::vector<Point> &points)
    {
        Circle c = fromOne(points[0]);
        for (int i = 1; i < static_cast<int>(points.size()); i++)
        {
            if (inside(c, points[i])) continue;
            c = fromOne(points[i]);
            for (int j = 0; j < i; j++)
            {
                if (inside(c, points[j])) continue;
                c = fromTwo(points[i], points[j]);
                for (int k = 0; k < j; k++)
                {
                    if (inside(c, points[k])) continue;
                    Circle tri;
                    if (fromThree(points[i], points[j], points[k], tri))
                        c = tri;
                    else
                    {
                        Circle ci = fromTwo(points[i], points[j]);
                        Circle cj = fromTwo(points[i], points[k]);
                        Circle ck = fromTwo(points[j], points[k]);
                        c = {{0.0L, 0.0L}, INF};
                        if (inside(ci, points[k]) && ci.radius2 < c.radius2) c = ci;
                        if (inside(cj, points[j]) && cj.radius2 < c.radius2) c = cj;
                        if (inside(ck, points[i]) && ck.radius2 < c.radius2) c = ck;
                    }
                }
            }
        }
        return c;
    }
}

Megiddo::Megiddo()
{
    m_stats = {0, false, 0};
}

Circle Megiddo::solve(const std::vector<Point> &points)
{
    if (points.empty())
        throw std::invalid_argument("At least one point is required");

    m_stats = {0, false, static_cast<int>(points.size())};
    // Move the coordinate origin near the data before doing geometry.
    // This greatly reduces cancellation for large translated inputs.
    Point origin = points[0];
    std::vector<Point> shifted;
    shifted.reserve(points.size());
    for (const Point &p : points)
        shifted.push_back(sub(p, origin));
    
    Real scale = 0.0L;
    
    for(const Point &p : shifted){
        scale = std::max(scale,std::max(fabsl(p.x),fabsl(p.y)));
    }    
    
    if(scale==0.0L) return {origin, 0.0L};
    
    if(scale > 1.0L) scale = 1.0L;
    
    for( Point &p : shifted){
        p.x /= scale;
        p.y /= scale;
    }
    std::vector<Point> active = shifted;
    Circle result;
    bool solved = false;

    try
    {
        while (static_cast<int>(active.size()) > BRUTE_FORCE_LIMIT)
        {
            m_stats.iterations++;
            if (prune(active, result))
            {
                solved = true;
                break;
            }
        }
        m_stats.points_left = static_cast<int>(active.size());
        if (!solved)
            result = bruteForce(active);

        for (const Point &p : shifted)
            if (!inside(result, p))
                throw std::runtime_error("Verification failed");
    }
    catch (const std::exception &)
    {
        m_stats.used_fallback = true;
        result = incrementalFallback(shifted);
        m_stats.points_left = static_cast<int>(active.size());
    }

    result.center = add(mul(result.center, scale), origin);
    result.radius2 *= scale*scale;
    return result;
}

SolverStats Megiddo::getStats() const
{
    return m_stats;
}
