// A direct check, with no SAT solver, that B blocks of size K cannot cover all triples of V
// points, when counting forces every point into exactly r = B*K/V blocks.
//
//   c++ -O3 -std=c++17 -o refute refute.cpp
//   ./refute LIST.g6 15 6 30 [part parts [every]]
//
// LIST holds every possible "link": the r blocks through a point, with that point removed.
// Order the links, those with the most frequent pair first. In a hypothetical covering call 0
// a point whose link L comes first, and p a point meeting 0 as often as any: in s blocks.
// No pair then lies in more than s blocks, and p's link is on the list, no earlier than L, and
// contains the same s blocks. Try every such link in every labelling. The two links fix 2r-s
// blocks; the other B-2r+s avoid both 0 and p. Fill those in point by point, using only that
// every pair lies in at least LAM blocks and every triple in at least one.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <tuple>
#include <vector>
typedef unsigned u32;
typedef std::array<unsigned short, 16> Col; // for each point, the set of blocks through it
static int V, K, B, r, LAM, U, cap;         // U = V-2 points besides 0 and p; cap = s
static u32 row[64];                         // blocks so far, as sets of the U points
static unsigned long long joins, alive, steps, found;
static int bits(u32 x) { return __builtin_popcount(x); }

// ---- filling in the remaining blocks ----
// A choice for one point is a subset of the k <= 5 new blocks, so a set of choices is 32 bits.
static u32 meets[32], within[6], through[5], front[32];
static void tables() {
    for (u32 t = 0; t < 32; t++) for (u32 z = 0; z < 32; z++) {
        if (t & z) meets[t] |= 1u << z;                  // choices sharing a block with t
        if (!(z & t & ~(z << 1))) front[t] |= 1u << z;   // choices using tied blocks from the front
    }
    for (u32 z = 0; z < 32; z++) {
        for (int m = bits(z); m <= 5; m++) within[m] |= 1u << z;
        for (int x = 0; x < 5; x++) if (z >> x & 1) through[x] |= 1u << z;
    }
}
static bool solve(u32 A, int R, int n, const u32 *W);
struct Fill { u32 A; int R, n, q, k; const u32 *W; int lo[16], room[5]; u32 miss[16], T[16]; };

// Place every point of `todo` on the k new blocks through q. dom[i]: choices left for point i.
// spare: meetings with q beyond the minimum still to spend. Bit x of tie: block x equals block x-1 so far.
static bool fill(Fill &f, u32 todo, int spare, u32 tie, const u32 *dom) {
    steps++;
    if (!todo) {
        if (spare) return false;
        u32 W2[16];
        for (int x = 0; x < f.k; x++) row[f.n + x] = 1u << f.q;
        for (int i = 0; i < U; i++) {
            W2[i] = f.W[i];
            if (i == f.q || !(f.A >> i & 1)) continue;
            W2[i] |= f.T[i] << f.n;
            for (int x = 0; x < f.k; x++) row[f.n + x] |= (f.T[i] >> x & 1) << i;
        }
        return solve(f.A & ~(1u << f.q), f.R - f.k, f.n + f.k, W2);
    }
    int left = bits(todo), pick = -1, fewest = 33;
    u32 usable = ~0u, choices = 0;
    for (int x = 0; x < f.k; x++) {
        if (f.room[x] > left) return false;
        if (f.room[x] == left) usable &= through[x];
        if (!f.room[x]) usable &= ~through[x];
    }
    for (u32 z = todo; z; z &= z - 1) {
        int i = __builtin_ctz(z);
        u32 c = dom[i] & usable & within[std::min(5, f.lo[i] + spare)];
        if (!c) return false;
        if (bits(c) < fewest) { fewest = bits(c); pick = i; choices = c; }
    }
    todo &= ~(1u << pick);
    // Blocks tied so far are interchangeable, so the choice may use them from the front.
    for (choices &= front[tie]; choices; choices &= choices - 1) {
        u32 t = __builtin_ctz(choices), next[16];
        for (u32 z = todo; z; z &= z - 1) {
            int i = __builtin_ctz(z);
            next[i] = f.miss[pick] >> i & 1 ? dom[i] & meets[t] : dom[i];
        }
        f.T[pick] = t;
        for (int x = 0; x < f.k; x++) f.room[x] -= t >> x & 1;
        bool hit = fill(f, todo, spare - (bits(t) - f.lo[pick]), tie & ~(t ^ (t << 1)), next);
        for (int x = 0; x < f.k; x++) f.room[x] += t >> x & 1;
        if (hit) return true;
    }
    return false;
}

// A: points still active. R: blocks still to place, all inside A. n: blocks so far.
// W[i]: the set of blocks through point i. True if some completion covers everything.
static bool solve(u32 A, int R, int n, const u32 *W) {
    int d[16], slack[16], lo[16][16], hi[16][16];
    u32 miss[16][16];
    for (int i = 0; i < U; i++) if (A >> i & 1) {
        d[i] = r - bits(W[i]);              // blocks still needed at i
        if (d[i] < 0 || d[i] > R) return false;
        slack[i] = (K - 1) * d[i];
    }
    for (int i = 0; i < U; i++) if (A >> i & 1) for (int j = i + 1; j < U; j++) if (A >> j & 1) {
        u32 both = W[i] & W[j], covered = 1u << i | 1u << j;
        int have = bits(both), h = std::min(cap - have, std::min(d[i], d[j]));
        int l = std::max(std::max(LAM - have, 0), d[i] + d[j] - R);
        if (l > h) return false;
        for (; both; both &= both - 1) covered |= row[__builtin_ctz(both)];
        u32 m = A & ~covered;               // points k with the triple ijk not covered yet
        l = std::max(l, (bits(m) + K - 3) / (K - 2));
        if (l > h || (slack[i] -= l) < 0 || (slack[j] -= l) < 0) return false;
        lo[i][j] = lo[j][i] = l; hi[i][j] = hi[j][i] = h; miss[i][j] = miss[j][i] = m;
    }
    if (!R) return true;                    // nothing missing, by the tests above
    int q = -1;
    for (int i = 0; i < U; i++) if ((A >> i & 1) && d[i] <= 5)
        if (q < 0 || 5 * d[i] + 2 * slack[i] < 5 * d[q] + 2 * slack[q]) q = i;
    if (q < 0 || n + d[q] > 32) { puts("INCOMPLETE: no point to branch on"); exit(1); }
    Fill f; f.A = A; f.R = R; f.n = n; f.q = q; f.k = d[q]; f.W = W;
    u32 dom[16], todo = A & ~(1u << q);
    for (int i = 0; i < U; i++) if (todo >> i & 1) {
        f.lo[i] = lo[q][i]; f.miss[i] = miss[q][i];
        dom[i] = within[std::min(std::min(5, hi[q][i]), lo[q][i] + slack[i])];
        if (f.lo[i]) dom[i] &= ~within[f.lo[i] - 1];
        if (f.k < 5) dom[i] &= (1u << (1 << f.k)) - 1;
    }
    for (int x = 0; x < f.k; x++) f.room[x] = K - 1;
    return fill(f, todo, slack[q], ((1u << f.k) - 1) & ~1u, dom);
}

// ---- links and their labellings ----
static Col decode(const std::string &s) {   // graph6, blocks first, then points
    Col c{};
    int n = r + V - 1, bit = 0;
    if ((int)s.size() != 1 + (n * (n - 1) / 2 + 5) / 6 || s[0] - 63 != n) { puts("not a link: wrong length"); exit(1); }
    for (int j = 1; j < n; j++) for (int i = 0; i < j; i++, bit++)
        if ((s[1 + bit / 6] - 63) >> (5 - bit % 6) & 1) {
            if (i >= r || j < r) { puts("not bipartite"); exit(1); }
            c[j - r] |= 1 << i;
        }
    return c;
}
// Mark link c at point q. Returns the pattern of the blocks through q on the other U points,
// in standard form, and collects the other blocks in every labelling that gives this form.
static std::vector<int> mark(const Col &c, int q, std::set<Col> &out) {
    std::vector<int> in, rest, best;
    for (int b = 0; b < r; b++) (c[q] >> b & 1 ? in : rest).push_back(b);
    int s = in.size();
    std::vector<int> perm(s);
    std::iota(perm.begin(), perm.end(), 0);
    std::vector<std::vector<std::pair<int, int>>> labels;
    do {
        std::vector<std::pair<int, int>> points;
        for (int x = 0; x < V - 1; x++) if (x != q) {
            int shared = 0, own = 0;
            for (int b = 0; b < s; b++) shared |= (c[x] >> in[perm[b]] & 1) << b;
            for (size_t b = 0; b < rest.size(); b++) own |= (c[x] >> rest[b] & 1) << b;
            points.push_back({shared, own});
        }
        std::sort(points.begin(), points.end());
        std::vector<int> key;
        for (auto &x : points) key.push_back(x.first);
        if (best.empty() || key < best) { best = key; labels.clear(); }
        if (key == best) labels.push_back(points);
    } while (std::next_permutation(perm.begin(), perm.end()));
    std::sort(labels.begin(), labels.end());
    labels.erase(std::unique(labels.begin(), labels.end()), labels.end());
    for (auto &points : labels) for (bool more = true; more;) {
        std::vector<int> blocks(rest.size(), 0);
        for (int x = 0; x < U; x++) for (size_t b = 0; b < rest.size(); b++) blocks[b] |= (points[x].second >> b & 1) << x;
        std::sort(blocks.begin(), blocks.end());
        Col e{};
        for (int x = 0; x < U; x++) for (size_t b = 0; b < rest.size(); b++) e[x] |= (blocks[b] >> x & 1) << b;
        out.insert(e);
        more = false;                       // next arrangement of points with equal patterns
        for (int a = 0, z; a < U && !more; a = z) {
            for (z = a; z < U && points[z].first == points[a].first; z++) {}
            more = std::next_permutation(points.begin() + a, points.begin() + z);
        }
    }
    return best;
}

// Print a completed covering, after checking every triple from scratch.
static void report(int s) {
    std::vector<u32> blocks;
    for (int b = 0; b < B; b++)
        blocks.push_back(row[b] << 2 | (b < r ? 1 : 0) | (b < s || (b >= r && b < 2 * r - s) ? 2 : 0));
    for (u32 b : blocks) if (bits(b) != K) { puts("bug: wrong block size"); exit(1); }
    for (int i = 0; i < V; i++) for (int j = 0; j < i; j++) for (int k = 0; k < j; k++) {
        u32 t = 1u << i | 1u << j | 1u << k;
        if (std::none_of(blocks.begin(), blocks.end(), [&](u32 b) { return (b & t) == t; })) { puts("bug: triple missed"); exit(1); }
    }
    if (!found++) {
        printf("covering with %d blocks:", B);
        for (u32 b : blocks) { printf(" "); for (int i = 0; i < V; i++) if (b >> i & 1) printf("%c", 'a' + i); }
        puts("");
    }
}

int main(int argc, char **argv) {
    if (argc < 5) { puts("refute LIST.g6 V K B [part parts [every]]"); return 1; }
    V = atoi(argv[2]); K = atoi(argv[3]); B = atoi(argv[4]); U = V - 2; r = B * K / V;
    LAM = (V - 2 + K - 3) / (K - 2);
    int part = argc > 6 ? atoi(argv[5]) : 0, parts = argc > 6 ? atoi(argv[6]) : 1, every = argc > 7 ? atoi(argv[7]) : 1;
    if (r * V != B * K || U > 16 || B > 32) { puts("unsupported parameters"); return 1; }

    tables();
    std::vector<Col> links;
    std::ifstream in(argv[1]);
    for (std::string line; std::getline(in, line);) links.push_back(decode(line));
    if (links.empty()) { printf("no links in %s\n", argv[1]); return 1; }
    int count = links.size();

    // Mark every link at each of its most frequent points, and file the labelled results by pattern.
    struct Mark { int pattern; Col one; };
    std::vector<std::vector<Mark>> marks(count);
    std::map<std::vector<int>, int> ids;
    std::vector<std::vector<int>> pattern;
    std::vector<std::vector<std::pair<int, Col>>> file;   // pattern -> (link, its other blocks)
    std::vector<int> most(count, 0), rank(count), order(count);
    size_t labelled = 0;
    for (int c = 0; c < count; c++) {
        for (int x = 0; x < V - 1; x++) most[c] = std::max(most[c], bits(links[c][x]));
        std::map<int, std::set<Col>> mine;
        for (int x = 0; x < V - 1; x++) if (bits(links[c][x]) == most[c]) {
            std::set<Col> out;
            std::vector<int> key = mark(links[c], x, out);
            auto where = ids.insert({key, (int)ids.size()});
            if (where.second) { pattern.push_back(key); file.push_back({}); }
            marks[c].push_back({where.first->second, *out.begin()});
            mine[where.first->second].insert(out.begin(), out.end());
        }
        for (auto &m : mine) { labelled += m.second.size(); for (auto &e : m.second) file[m.first].push_back({c, e}); }
    }
    // Any order with the largest `most` first is sound. Cheap links early keeps the work small.
    std::vector<size_t> cost(count, SIZE_MAX);
    for (int c = 0; c < count; c++) for (auto &m : marks[c]) cost[c] = std::min(cost[c], file[m.pattern].size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return std::make_tuple(-most[a], cost[a], a) < std::make_tuple(-most[b], cost[b], b); });
    for (int i = 0; i < count; i++) rank[order[i]] = i;
    for (auto &f : file) std::sort(f.begin(), f.end(), [&](auto &a, auto &b) { return rank[a.first] > rank[b.first]; });

    int done = 0;
    unsigned long long total = 0;
    for (int at = 0; at < count; at++) {
        int c = order[at], s = most[c];
        const Mark *best = nullptr;
        size_t fewest = SIZE_MAX;
        for (auto &m : marks[c]) {
            auto &f = file[m.pattern];
            size_t n = std::partition_point(f.begin(), f.end(), [&](auto &e) { return rank[e.first] >= at; }) - f.begin();
            if (n < fewest) { fewest = n; best = &m; }
        }
        total += fewest;
        if (at % parts != part || at / parts % every) continue;
        done++;
        cap = s;
        const std::vector<int> &S = pattern[best->pattern];
        for (size_t e = 0; e < fewest; e++) {
            joins++;
            const Col &E = file[best->pattern][e].second;
            u32 W[16];
            bool ok = true;
            for (int x = 0; x < U && ok; x++) {
                W[x] = S[x] | best->one[x] << s | E[x] << r;
                for (int y = 0; y < x && ok; y++) ok = bits(W[x] & W[y]) <= cap;
            }
            if (!ok) continue;
            for (int b = 0; b < 2 * r - s; b++) {
                row[b] = 0;
                for (int x = 0; x < U; x++) row[b] |= (W[x] >> b & 1) << x;
            }
            unsigned long long before = steps;
            if (solve((1u << U) - 1, B - 2 * r + s, 2 * r - s, W)) report(s);
            alive += steps != before;
        }
    }
    printf("part %d/%d every %d: %d of %d links; %zu patterns, %zu labelled links; %llu of %llu joins, %llu reached the fill-in, %llu steps; coverings found: %llu\n",
           part, parts, every, done, count, pattern.size(), labelled, joins, total, alive, steps, found);
    return 0;
}
