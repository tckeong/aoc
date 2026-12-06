#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <cmath>
#include <fstream>
#include <vector>
#include <string>
#include <ranges>
#include <map>
#include <queue>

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
        auto             graph = build_graph();
        std::vector<int> corners;

        for (const auto &[node, edges] : graph) {
            if (edges.size() == 2) {
                corners.push_back(node);
            }
        }

        std::vector<std::map<int, int>> distances_from_corners;
        int                             middle_node = -1;

        for (int corner : corners) {
            distances_from_corners.push_back(bfs(graph, corner));
        }

        for (const auto &[node, _] : graph) {
            int distance = distances_from_corners[0][node];

            for (const auto &distances : distances_from_corners) {
                if (distances.at(node) != distance) {
                    distance = -1;
                    break;
                }
            }

            if (distance != -1) {
                middle_node = node;
                break;
            }
        }

        return middle_node;
    }

    // The graph is a square grid with scrambled labels. Give every node of interest
    // coordinates relative to one corner, then find the rotation/reflection + shift
    // that maps those onto the puzzle's coordinates for nodes 1, 2 and 3, and apply
    // the same mapping to node 2026.
    std::pair<i64, i64> part2()
    {
        auto                               graph = build_graph();
        std::map<int, std::pair<i64, i64>> coordinates;
        std::vector<int>                   corners;

        // Corners are the only nodes with exactly 2 neighbours.
        for (const auto &[node, edges] : graph) {
            if (edges.size() == 2) {
                corners.push_back(node);
            }
        }

        // Known puzzle coordinates of the three anchor nodes.
        coordinates[1] = {47, 30};
        coordinates[2] = {29, 59};
        coordinates[3] = {56, 35};

        // Side length in steps: a grid of k x k nodes has k - 1 steps per side.
        size_t n = std::sqrt(graph.size()) - 1;

        // c0 can be any corner. c1 must be adjacent to it (distance n), not the
        // opposite corner (distance 2n), otherwise the two distances can't be solved.
        auto distances_from_c0 = bfs(graph, corners[0]);
        int  c1                = corners[1];

        for (auto &corner : corners) {
            if (distances_from_c0[corner] == static_cast<int>(n)) {
                c1 = corner;
                break;
            }
        }

        auto distances_from_c1 = bfs(graph, c1);

        // Local coordinates with c0 at (0, 0). In a grid, BFS distance equals
        // Manhattan distance, so with a = position along the c0-c1 edge and
        // b = distance from that edge:
        //   d0 = a + b,  d1 = (n - a) + b
        // Adding gives b = (d0 + d1 - n) / 2, and then a = d0 - b.
        // Here x holds b and y holds a (axes swapped); step 5 tries swaps, so
        // this doesn't affect the result.
        std::map<int, std::pair<i64, i64>> corner_coordinates;

        for (int node : {1, 2, 3, 2026}) {
            i64 d0 = distances_from_c0[node];
            i64 d1 = distances_from_c1[node];

            i64 x = (d0 + d1 - n) / 2;
            i64 y = d0 - x;

            corner_coordinates[node] = {x, y};
        }

        // One of the 8 rotations/reflections of the square, chosen by the 3 bits of
        // mask: bit 0 swaps the axes, bit 1 flips x, bit 2 flips y. Swapping before
        // flipping makes the 8 masks cover all 8 symmetries exactly once.
        //
        // The local grid can sit in the puzzle's frame in 8 ways: c0 can be any of
        // the 4 corners, and c1 can lie in either of the 2 directions from it.
        //
        //   +------+------+--------+--------+-----------+---------------------------------+
        //   | mask | swap | flip x | flip y | (x, y) -> | meaning (x right, y up)         |
        //   +------+------+--------+--------+-----------+---------------------------------+
        //   |  0   |      |        |        | ( x,  y)  | identity                        |
        //   |  1   | yes  |        |        | ( y,  x)  | mirror across the line y = x    |
        //   |  2   |      |  yes   |        | (-x,  y)  | mirror left-right               |
        //   |  3   | yes  |  yes   |        | (-y,  x)  | rotate 90 deg counter-clockwise |
        //   |  4   |      |        |  yes   | ( x, -y)  | mirror top-bottom               |
        //   |  5   | yes  |        |  yes   | ( y, -x)  | rotate 90 deg clockwise         |
        //   |  6   |      |  yes   |  yes   | (-x, -y)  | rotate 180 deg                  |
        //   |  7   | yes  |  yes   |  yes   | (-y, -x)  | mirror across the line y = -x   |
        //   +------+------+--------+--------+-----------+---------------------------------+
        //
        // If y grows downwards instead, clockwise and counter-clockwise swap.
        auto transform = [](std::pair<i64, i64> p, int mask) -> std::pair<i64, i64> {
            auto [x, y] = p;
            if (mask & 1) {
                std::swap(x, y);
            }
            if (mask & 2) {
                x = -x;
            }
            if (mask & 4) {
                y = -y;
            }
            return {x, y};
        };

        // The right symmetry is the one where all three anchors need the same
        // shift to land on their known coordinates. Three anchors that aren't on
        // one line pick out exactly one mask.
        for (int mask = 0; mask < 8; ++mask) {
            // Shift = known puzzle coordinates - transformed local coordinates.
            auto shift_for = [&](int node) -> std::pair<i64, i64> {
                auto [tx, ty] = transform(corner_coordinates.at(node), mask);
                auto [gx, gy] = coordinates.at(node);
                return {gx - tx, gy - ty};
            };

            auto shift = shift_for(1);

            if (shift_for(2) == shift && shift_for(3) == shift) {
                // Map node 2026 the same way.
                auto [tx, ty] = transform(corner_coordinates.at(2026), mask);
                return {tx + shift.first, ty + shift.second};
            }
        }

        // No symmetry fits: the graph isn't the square grid we expected.
        return {-1, -1};
    }

private:
    std::vector<std::string> input;

    auto build_graph() -> std::map<int, std::vector<int>>
    {
        std::map<int, std::vector<int>> graph;

        for (const auto &line : input) {
            auto parts = std::views::split(line, '-') | std::ranges::to<std::vector<std::string>>();

            int a = std::stoi(parts[0]);

            for (const auto &v : std::views::split(parts[1], ',')) {
                std::string s = std::ranges::to<std::string>(v);
                int         b = std::stoi(s);

                graph[a].push_back(b);
                graph[b].push_back(a);
            }
        }

        return graph;
    }

    std::map<int, int> bfs(const std::map<int, std::vector<int>> &graph, int start)
    {
        std::map<int, int> distances;
        std::queue<int>    q;

        distances[start] = 0;
        q.push(start);

        while (!q.empty()) {
            int current = q.front();
            q.pop();

            for (int neighbour : graph.at(current)) {
                if (!distances.contains(neighbour)) {
                    if (!distances.contains(neighbour)) {
                        distances[neighbour] = distances[current] + 1;
                        q.push(neighbour);
                    }
                }
            }
        }

        return distances;
    }
};

#endif // SOLUTION_HPP