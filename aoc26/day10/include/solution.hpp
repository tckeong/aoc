#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <vector>
#include <string>
#include <queue>
#include <unordered_set>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <stdexcept>

#include "types.hpp"

class Solution
{
public:
    Solution(std::string filename)
    {
        std::ifstream file(filename);
        std::string   line;
        while (std::getline(file, line)) {
            input.push_back(line);
        }
    };

    i64 part1()
    {
        std::vector<std::vector<std::string>> regions;
        std::vector<std::string>              temp;

        for (auto &line : input) {
            if (line.empty()) {
                regions.push_back(temp);
                temp.clear();
            } else {
                temp.push_back(line);
            }
        }

        if (!temp.empty()) {
            regions.push_back(temp);
        }

        i64 result = 1;

        for (auto &region : regions) {
            result *= bfs(region);
        }

        return result;
    }

    // Part 2: one instruction string moves every robot in a region at the same time
    // (a robot that hits a wall stays put, and robots may walk off their 'S' again).
    // For each region, find the length of the shortest string that leaves every robot
    // on its own 'S' at the same moment.
    i64 part2()
    {
        std::vector<std::vector<std::string>> regions;
        std::vector<std::string>              temp;

        for (auto &line : input) {
            if (line.empty()) {
                regions.push_back(temp);
                temp.clear();
            } else {
                temp.push_back(line);
            }
        }

        if (!temp.empty()) {
            regions.push_back(temp);
        }

        i64 result = 1;

        for (auto &region : regions) {
            result *= astar(region);
        }

        return result;
    }

private:
    std::vector<std::string>            input;
    const std::vector<std::vector<int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

    i64 bfs(const std::vector<std::string> &region)
    {
        std::queue<std::vector<i64>> q;

        const int n = region.size();
        const int m = region[0].size();

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (region[i][j] == '@') {
                    q.push({i, j, 0});
                }
            }
        }

        auto pair_hash = [](const std::pair<i64, i64> &p) {
            return std::hash<i64>()(p.first) ^ std::hash<i64>()(p.second);
        };

        i64                                                          result = 0;
        std::unordered_set<std::pair<i64, i64>, decltype(pair_hash)> visited;

        while (!q.empty()) {
            auto cur = q.front();
            i64  x = cur[0], y = cur[1], dist = cur[2];
            q.pop();

            if (x < 0 || x >= n || y < 0 || y >= m) {
                continue;
            }

            visited.insert({x, y});

            if (region[x][y] == '#') {
                continue;
            }

            if (region[x][y] == 'S') {
                result += dist;
                continue;
            }

            for (const auto &dir : directions) {
                if (!visited.contains({x + dir[0], y + dir[1]})) {
                    q.push({x + dir[0], y + dir[1], dist + 1});
                }
            }
        }

        return result;
    }

    // Part 2 helpers. A cell is encoded as a single number x * m + y, so a robot's
    // position is one i64 and the whole region's state is a vector<i64>.

    // Where a robot at `pos` ends up after instruction d. A wall (or the edge) means
    // stay put, which is what lets robots in different mazes "wait" for each other.
    i64 move(const std::vector<std::string> &region, i64 pos, int d)
    {
        const int n = region.size();
        const int m = region[0].size();

        i64 x = pos / m + directions[d][0], y = pos % m + directions[d][1];

        if (x < 0 || x >= n || y < 0 || y >= m || region[x][y] == '#') {
            return pos;
        }

        return x * m + y;
    }

    // Reverse of move(): every cell that lands on `pos` after instruction d.
    // There are at most two: the open cell behind `pos`, and `pos` itself if d is
    // blocked. Several cells can map to the same cell, so move() can't simply be undone;
    // this is what lets pair_bfs search backward from the goal.
    std::vector<i64> prev(const std::vector<std::string> &region, i64 pos, int d)
    {
        const int n = region.size();
        const int m = region[0].size();

        std::vector<i64> result;

        i64 x = pos / m - directions[d][0], y = pos % m - directions[d][1];

        if (x >= 0 && x < n && y >= 0 && y < m && region[x][y] != '#') {
            result.push_back(x * m + y); // stepped in from behind
        }

        if (move(region, pos, d) == pos) {
            result.push_back(pos); // bumped into a wall
        }

        return result;
    }

    // Plain BFS from a robot's '@' to the 'S' of its own maze, used to pair each
    // robot with its goal. Returns -1 if no 'S' is reachable.
    i64 find_goal(const std::vector<std::string> &region, i64 start)
    {
        const int m = region[0].size();

        std::queue<i64>         q;
        std::unordered_set<i64> visited = {start};
        q.push(start);

        while (!q.empty()) {
            i64 cur = q.front();
            q.pop();

            if (region[cur / m][cur % m] == 'S') {
                return cur;
            }

            for (int d = 0; d < 4; ++d) {
                i64 next = move(region, cur, d);
                if (!visited.contains(next)) {
                    visited.insert(next);
                    q.push(next);
                }
            }
        }

        return -1;
    }

    // Exact answer to the two-robot version of the problem, for every pair of positions.
    // Result maps key a * cells + b -> fewest instructions that put robot A (at a) and
    // robot B (at b) on their goals at the same time. A missing key means impossible.
    //
    // Searching backward from (goal_a, goal_b) fills the whole table with one BFS;
    // a forward search would need one BFS per starting pair.
    std::unordered_map<i64, i64> pair_bfs(const std::vector<std::string> &region, i64 goal_a,
                                          i64 goal_b)
    {
        const i64 cells = region.size() * region[0].size();

        std::queue<std::vector<i64>> q;
        std::unordered_map<i64, i64> dist = {{goal_a * cells + goal_b, 0}};
        q.push({goal_a, goal_b, 0});

        while (!q.empty()) {
            auto cur = q.front();
            i64  a = cur[0], b = cur[1], d = cur[2];
            q.pop();

            // Both robots receive the same instruction, so a predecessor pair is any
            // combination of A's and B's predecessors under the same direction.
            for (int dir = 0; dir < 4; ++dir) {
                for (i64 pa : prev(region, a, dir)) {
                    for (i64 pb : prev(region, b, dir)) {
                        if (!dist.contains(pa * cells + pb)) {
                            dist[pa * cells + pb] = d + 1;
                            q.push({pa, pb, d + 1});
                        }
                    }
                }
            }
        }

        return dist;
    }

    // Shortest instruction string for one region, or -1 if none exists.
    //
    // State = positions of all k robots; each instruction moves every robot, giving one
    // next state. Plain BFS over these states is too big (~15^12 for 12 robots), so this
    // is A*: always expand the state with the smallest (moves so far + estimate left).
    //
    // Estimate: the worst exact two-robot distance over all pairs. Any string that
    // solves every robot also solves each pair, so the estimate never overestimates,
    // and therefore the first time the goal is popped its distance is the shortest.
    i64 astar(const std::vector<std::string> &region)
    {
        const int n     = region.size();
        const int m     = region[0].size();
        const i64 cells = (i64)n * m;

        // starts[r] / goals[r] are robot r's '@' and the 'S' of the same maze.
        std::vector<i64> starts, goals;

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (region[i][j] == '@') {
                    starts.push_back(i * m + j);
                    goals.push_back(find_goal(region, i * m + j));
                }
            }
        }

        const int k = starts.size();

        // pair_dist[i][j] (i < j only) is pair_bfs's table for robots i and j.
        // k robots -> k*(k-1)/2 small BFS runs, cheap compared with the main search.
        std::vector<std::vector<std::unordered_map<i64, i64>>> pair_dist(
            k, std::vector<std::unordered_map<i64, i64>>(k));

        for (int i = 0; i < k; ++i) {
            for (int j = i + 1; j < k; ++j) {
                pair_dist[i][j] = pair_bfs(region, goals[i], goals[j]);
            }
        }

        // Lower bound on instructions still needed from `pos`: the max over all pairs.
        // Returns -1 if some pair can never finish together from here, so the state is
        // a dead end.
        auto heuristic = [&](const std::vector<i64> &pos) -> i64 {
            i64 h = 0;

            for (int i = 0; i < k; ++i) {
                for (int j = i + 1; j < k; ++j) {
                    auto it = pair_dist[i][j].find(pos[i] * cells + pos[j]);

                    if (it == pair_dist[i][j].end()) {
                        return -1;
                    }

                    h = std::max(h, it->second);
                }
            }

            return h;
        };

        // Order-sensitive hash so (a, b) and (b, a) don't collide (XOR alone would).
        auto vec_hash = [](const std::vector<i64> &v) {
            u64 h = 0;

            for (i64 x : v) {
                h = h * 1000003 ^ (u64)x;
            }

            return std::hash<u64>()(h);
        };

        // pq entry: {f = dist + h, dist, pos_0, ..., pos_{k-1}}. std::greater<> compares
        // vectors lexicographically, so the smallest f comes out first.
        // best[state] = fewest instructions found so far to reach that state.
        std::priority_queue<std::vector<i64>, std::vector<std::vector<i64>>, std::greater<>> pq;
        std::unordered_map<std::vector<i64>, i64, decltype(vec_hash)>                        best;

        best[starts]           = 0;
        std::vector<i64> first = {heuristic(starts), 0};
        first.insert(first.end(), starts.begin(), starts.end());
        pq.push(first);

        while (!pq.empty()) {
            auto             cur  = pq.top();
            i64              dist = cur[1];
            std::vector<i64> pos(cur.begin() + 2, cur.end());
            pq.pop();

            // Every robot is on its 'S' at once. Safe to stop: the estimate never
            // overestimates, so nothing left in the queue can lead to a shorter string.
            if (pos == goals) {
                return dist;
            }

            // A state can be pushed several times; skip copies made outdated by a
            // shorter route found later.
            if (dist > best[pos]) {
                continue;
            }

            // Try each instruction; it moves all robots at once.
            for (int d = 0; d < 4; ++d) {
                std::vector<i64> next(k);
                for (int r = 0; r < k; ++r) {
                    next[r] = move(region, pos[r], d);
                }

                // Dead end: some pair can never finish together from here.
                i64 h = heuristic(next);
                if (h < 0) {
                    continue;
                }

                // Only keep `next` if this route to it is shorter than any seen so far.
                if (best.contains(next) && best[next] <= dist + 1) {
                    continue;
                }

                best[next] = dist + 1;

                std::vector<i64> entry = {dist + 1 + h, dist + 1};
                entry.insert(entry.end(), next.begin(), next.end());
                pq.push(entry);
            }
        }

        // Queue exhausted: no instruction string works for this region.
        return -1;
    }
};

#endif // SOLUTION_HPP