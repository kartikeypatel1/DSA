#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

struct Point {
    long long x, y;
    bool operator==(const Point &other) const {
        return x == other.x && y == other.y;
    }
};

long long cross(const Point &a, const Point &b, const Point &c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

long long dot(const Point &a, const Point &b) {
    return a.x * b.x + a.y * b.y;
}

long long gcd_ll(long long a, long long b) {
    a = abs(a);
    b = abs(b);
    while (b) {
        a %= b;
        swap(a, b);
    }
    return a;
}

struct Polygon {
    vector<Point> pts;
    long long twice_area = 0;
    long long min_x = 0, max_x = 0, min_y = 0, max_y = 0;

    void normalize() {
        long long area2 = 0;
        int n = pts.size();
        for (int i = 0; i < n; ++i) {
            int j = (i + 1) % n;
            area2 += pts[i].x * pts[j].y - pts[j].x * pts[i].y;
        }
        if (area2 < 0) {
            reverse(pts.begin(), pts.end());
            area2 = -area2;
        }
        twice_area = area2;

        vector<Point> clean;
        for (int i = 0; i < n; ++i) {
            Point prev = pts[(i - 1 + n) % n];
            Point curr = pts[i];
            Point next = pts[(i + 1) % n];
            if (cross(prev, curr, next) != 0) {
                clean.push_back(curr);
            }
        }
        pts = move(clean);
        update_bbox();
    }

    void update_bbox() {
        min_x = max_x = pts[0].x;
        min_y = max_y = pts[0].y;
        for (const auto &p : pts) {
            min_x = min(min_x, p.x);
            max_x = max(max_x, p.x);
            min_y = min(min_y, p.y);
            max_y = max(max_y, p.y);
        }
    }
};

bool is_rectangle(const Polygon &poly) {
    if (poly.pts.size() != 4) return false;
    for (int i = 0; i < 4; ++i) {
        Point a = poly.pts[i];
        Point b = poly.pts[(i + 1) % 4];
        Point c = poly.pts[(i + 2) % 4];
        Point v1 = {b.x - a.x, b.y - a.y};
        Point v2 = {c.x - b.x, c.y - b.y};
        if (dot(v1, v2) != 0) return false;
    }
    return true;
}

bool strictly_inside_doubled(long long px2, long long py2, const Polygon &poly) {
    int n = poly.pts.size();
    for (int i = 0; i < n; ++i) {
        Point a = {poly.pts[i].x * 2, poly.pts[i].y * 2};
        Point b = {poly.pts[(i + 1) % n].x * 2, poly.pts[(i + 1) % n].y * 2};
        long long c = (b.x - a.x) * (py2 - a.y) - (b.y - a.y) * (px2 - a.x);
        if (c == 0 && min(a.x, b.x) <= px2 && px2 <= max(a.x, b.x) &&
            min(a.y, b.y) <= py2 && py2 <= max(a.y, b.y)) {
            return false;
        }
    }

    bool inside = false;
    for (int i = 0; i < n; ++i) {
        long long x1 = poly.pts[i].x * 2, y1 = poly.pts[i].y * 2;
        long long x2 = poly.pts[(i + 1) % n].x * 2, y2 = poly.pts[(i + 1) % n].y * 2;
        if ((y1 > py2) != (y2 > py2)) {
            long long num = (py2 - y1) * (x2 - x1);
            long long den = y2 - y1;
            if (den < 0) {
                num = -num;
                den = -den;
            }
            if (x1 * den + num > px2 * den) {
                inside = !inside;
            }
        }
    }
    return inside;
}

bool proper_intersect(Point a, Point b, Point c, Point d) {
    long long c1 = cross(a, b, c);
    long long c2 = cross(a, b, d);
    long long c3 = cross(c, d, a);
    long long c4 = cross(c, d, b);
    return ((c1 > 0 && c2 < 0) || (c1 < 0 && c2 > 0)) &&
           ((c3 > 0 && c4 < 0) || (c3 < 0 && c4 > 0));
}

bool polygons_overlap(const Polygon &p1, const Polygon &p2) {
    if (p1.max_x <= p2.min_x || p2.max_x <= p1.min_x ||
        p1.max_y <= p2.min_y || p2.max_y <= p1.min_y) {
        return false;
    }

    int n1 = p1.pts.size(), n2 = p2.pts.size();
    for (int i = 0; i < n1; ++i) {
        Point a = p1.pts[i], b = p1.pts[(i + 1) % n1];
        for (int j = 0; j < n2; ++j) {
            Point c = p2.pts[j], d = p2.pts[(j + 1) % n2];
            if (proper_intersect(a, b, c, d)) return true;

            if (cross(a, b, c) == 0 && cross(a, b, d) == 0) {
                Point v1 = {b.x - a.x, b.y - a.y};
                Point v2 = {d.x - c.x, d.y - c.y};
                if (dot(v1, v2) > 0) {
                    if (v1.x != 0) {
                        long long l1 = min(a.x, b.x), r1 = max(a.x, b.x);
                        long long l2 = min(c.x, d.x), r2 = max(c.x, d.x);
                        if (max(l1, l2) < min(r1, r2)) return true;
                    } else {
                        long long l1 = min(a.y, b.y), r1 = max(a.y, b.y);
                        long long l2 = min(c.y, d.y), r2 = max(c.y, d.y);
                        if (max(l1, l2) < min(r1, r2)) return true;
                    }
                }
            }
        }
    }

    for (int i = 0; i < n1; ++i) {
        Point a = p1.pts[i], b = p1.pts[(i + 1) % n1];
        if (strictly_inside_doubled(a.x * 2, a.y * 2, p2)) return true;
        if (strictly_inside_doubled(a.x + b.x, a.y + b.y, p2)) return true;
    }
    for (int j = 0; j < n2; ++j) {
        Point c = p2.pts[j], d = p2.pts[(j + 1) % n2];
        if (strictly_inside_doubled(c.x * 2, c.y * 2, p1)) return true;
        if (strictly_inside_doubled(c.x + d.x, c.y + d.y, p1)) return true;
    }

    return false;
}

bool find_first_uncovered(const vector<Polygon> &placed, long long W, long long H,
                          long long &out_s, long long &out_t) {
    if (placed.empty()) {
        out_s = 0;
        out_t = 0;
        return true;
    }

    vector<long long> ys = {0, H};
    for (const auto &p : placed) {
        for (const auto &pt : p.pts) {
            ys.push_back(pt.y);
        }
    }
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());

    const double eps = 1e-6;
    for (size_t k = 0; k + 1 < ys.size(); ++k) {
        long long y0 = ys[k];
        double yt = y0 + eps;
        vector<pair<double, double>> intervals;

        for (const auto &p : placed) {
            vector<double> xs;
            int n = p.pts.size();
            for (int i = 0; i < n; ++i) {
                Point a = p.pts[i], b = p.pts[(i + 1) % n];
                if ((a.y <= y0 && b.y > y0) || (b.y <= y0 && a.y > y0)) {
                    double x = a.x + (yt - a.y) * (double)(b.x - a.x) / (double)(b.y - a.y);
                    xs.push_back(x);
                }
            }
            sort(xs.begin(), xs.end());
            for (size_t i = 0; i + 1 < xs.size(); i += 2) {
                intervals.push_back({xs[i], xs[i + 1]});
            }
        }

        sort(intervals.begin(), intervals.end());
        double covered = 0.0;
        for (const auto &iv : intervals) {
            if (iv.first > covered + 1e-9) break;
            covered = max(covered, iv.second);
            if (covered >= W - 1e-9) break;
        }

        if (covered < W - 1e-9) {
            long long s_round = llround(covered);
            if (abs(covered - s_round) > 1e-4) {
                out_s = -1;
                out_t = -1;
                return true;
            }
            out_s = s_round;
            out_t = y0;
            return true;
        }
    }
    return false;
}

bool solve_tiling(const vector<Polygon> &polys, long long W, long long H,
                  long long ux, long long uy, long long L2,
                  int used_mask, vector<Polygon> &placed) {
    int m = polys.size();
    if (used_mask == (1 << m) - 1) return true;

    long long target_s, target_t;
    if (!find_first_uncovered(placed, W, H, target_s, target_t)) return false;
    if (target_s == -1) return false;

    for (int i = 0; i < m; ++i) {
        if (used_mask & (1 << i)) continue;
        if (i > 0 && !(used_mask & (1 << (i - 1))) && polys[i].pts == polys[i - 1].pts) {
            continue;
        }

        const Polygon &base = polys[i];
        for (const auto &v : base.pts) {
            long long ds = target_s - v.x;
            long long dt = target_t - v.y;

            long long num_x = ds * ux - dt * uy;
            long long num_y = ds * uy + dt * ux;
            if (num_x % L2 != 0 || num_y % L2 != 0) continue;

            if (base.min_x + ds < 0 || base.max_x + ds > W ||
                base.min_y + dt < 0 || base.max_y + dt > H) {
                continue;
            }

            Polygon shifted = base;
            for (auto &pt : shifted.pts) {
                pt.x += ds;
                pt.y += dt;
            }
            shifted.update_bbox();

            bool ok = true;
            for (const auto &prev : placed) {
                if (polygons_overlap(shifted, prev)) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;

            placed.push_back(move(shifted));
            if (solve_tiling(polys, W, H, ux, uy, L2, used_mask | (1 << i), placed)) {
                return true;
            }
            placed.pop_back();
        }
    }
    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int num_shreds;
    if (!(cin >> num_shreds)) return 0;

    vector<Polygon> shreds(num_shreds);
    for (int i = 0; i < num_shreds; ++i) {
        int k;
        cin >> k;
        shreds[i].pts.resize(k);
        for (int j = 0; j < k; ++j) {
            cin >> shreds[i].pts[j].x >> shreds[i].pts[j].y;
        }
        shreds[i].normalize();
    }

    vector<pair<long long, int>> subsets;
    for (int mask = 1; mask < (1 << num_shreds); ++mask) {
        long long sum_twice_area = 0;
        for (int i = 0; i < num_shreds; ++i) {
            if (mask & (1 << i)) sum_twice_area += shreds[i].twice_area;
        }
        if (sum_twice_area > 0 && sum_twice_area % 2 == 0) {
            subsets.push_back({sum_twice_area / 2, mask});
        }
    }
    sort(subsets.rbegin(), subsets.rend());

    long long best_area = 0;
    for (const auto &sub : subsets) {
        long long area = sub.first;
        int mask = sub.second;
        if (area <= best_area) break;

        vector<Polygon> selected;
        for (int i = 0; i < num_shreds; ++i) {
            if (mask & (1 << i)) selected.push_back(shreds[i]);
        }

        if (selected.size() == 1) {
            if (is_rectangle(selected[0])) {
                best_area = area;
                break;
            }
            continue;
        }

        vector<pair<long long, long long>> dirs;
        for (const auto &poly : selected) {
            int k = poly.pts.size();
            for (int j = 0; j < k; ++j) {
                Point a = poly.pts[j], b = poly.pts[(j + 1) % k];
                long long dx = b.x - a.x;
                long long dy = b.y - a.y;
                long long g = gcd_ll(dx, dy);
                dx /= g;
                dy /= g;
                while (!(dx > 0 && dy >= 0)) {
                    long long nx = -dy, ny = dx;
                    dx = nx;
                    dy = ny;
                }
                dirs.push_back({dx, dy});
            }
        }
        sort(dirs.begin(), dirs.end());
        dirs.erase(unique(dirs.begin(), dirs.end()), dirs.end());

        bool found = false;
        for (const auto &d : dirs) {
            long long ux = d.first, uy = d.second;
            long long L2 = ux * ux + uy * uy;
            if (area % L2 != 0) continue;

            long long k_prod = area / L2;

            vector<Polygon> st_polys(selected.size());
            long long max_w = 0, max_h = 0;
            for (size_t i = 0; i < selected.size(); ++i) {
                st_polys[i].pts.resize(selected[i].pts.size());
                for (size_t j = 0; j < selected[i].pts.size(); ++j) {
                    long long x = selected[i].pts[j].x;
                    long long y = selected[i].pts[j].y;
                    st_polys[i].pts[j] = {x * ux + y * uy, -x * uy + y * ux};
                }
                st_polys[i].update_bbox();
                // Shift to origin for symmetry-breaking comparison
                long long sx = st_polys[i].min_x, sy = st_polys[i].min_y;
                for (auto &pt : st_polys[i].pts) {
                    pt.x -= sx;
                    pt.y -= sy;
                }
                st_polys[i].update_bbox();
                max_w = max(max_w, st_polys[i].max_x);
                max_h = max(max_h, st_polys[i].max_y);
            }

            sort(st_polys.begin(), st_polys.end(), [](const Polygon &a, const Polygon &b) {
                if (a.pts.size() != b.pts.size()) return a.pts.size() < b.pts.size();
                for (size_t i = 0; i < a.pts.size(); ++i) {
                    if (a.pts[i].x != b.pts[i].x) return a.pts[i].x < b.pts[i].x;
                    if (a.pts[i].y != b.pts[i].y) return a.pts[i].y < b.pts[i].y;
                }
                return false;
            });

            for (long long k1 = 1; k1 * k1 <= k_prod; ++k1) {
                if (k_prod % k1 != 0) continue;
                long long k2 = k_prod / k1;

                vector<pair<long long, long long>> wh_pairs = {{k1 * L2, k2 * L2}};
                if (k1 != k2) wh_pairs.push_back({k2 * L2, k1 * L2});

                for (const auto &wh : wh_pairs) {
                    long long W = wh.first, H = wh.second;
                    if (W < max_w || H < max_h) continue;
                    vector<Polygon> placed;
                    if (solve_tiling(st_polys, W, H, ux, uy, L2, 0, placed)) {
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            if (found) break;
        }

        if (found) {
            best_area = area;
            break;
        }
    }

    cout << best_area;
    return 0;
}