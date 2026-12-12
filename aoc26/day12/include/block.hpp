#ifndef BLOCK_HPP
#define BLOCK_HPP

#include <array>
#include <functional>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "types.hpp"

// Real distances stay around 1e15, so INF + distance does not overflow.
constexpr i64 INF = 1'000'000'000'000'000'000;

// Ordered so that the side facing `side` is `3 - side`.
enum Side { North, West, East, South };

// An expanded room seen from outside: block[a][b] is the shortest distance inside it from the
// middle door of side a to the middle door of side b (INF if there is no path).
//
// This relies on a property of the input: in an expanded room, a border door that is not in the
// middle of its side never leads to another border door, so no shortest path uses it.
using Block = std::array<std::array<i64, 4>, 4>;

// Lay out `blocks` as `grid` says, with facing doors one step apart, and run Dijkstra from the
// middle door of each side. There is one node per (row, column, side).
inline Block compose(const std::vector<std::string>        &grid,
                     const std::unordered_map<char, Block> &blocks)
{
    constexpr int dr[] = {-1, 0, 0, 1};
    constexpr int dc[] = {0, -1, 1, 0};

    const int s       = grid.size();
    const int m       = s / 2;
    auto      node    = [s](int r, int c, int side) { return (r * s + c) * 4 + side; };
    const int doors[] = {node(0, m, North), node(m, 0, West), node(m, s - 1, East),
                         node(s - 1, m, South)};

    Block result;
    for (int a = 0; a < 4; ++a) {
        using Entry = std::pair<i64, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue;
        std::vector<i64>                                               best(4 * s * s, INF);

        auto relax = [&](int v, i64 d) {
            if (d < best[v]) {
                best[v] = d;
                queue.push({d, v});
            }
        };

        relax(doors[a], 0);
        while (!queue.empty()) {
            auto [d, u] = queue.top();
            queue.pop();
            if (d > best[u]) {
                continue;
            }

            const int r = u / 4 / s, c = u / 4 % s, side = u % 4;
            for (int b = 0; b < 4; ++b) {
                relax(node(r, c, b), d + blocks.at(grid[r][c])[side][b]);
            }

            const int nr = r + dr[side], nc = c + dc[side];
            if (nr >= 0 && nr < s && nc >= 0 && nc < s) {
                relax(node(nr, nc, 3 - side), d + 1);
            }
        }

        for (int b = 0; b < 4; ++b) {
            result[a][b] = best[doors[b]];
        }
    }
    return result;
}

#endif // BLOCK_HPP
