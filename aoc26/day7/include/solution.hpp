#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <cmath>
#include <fstream>
#include <vector>
#include <string>
#include <unordered_map>

#include "types.hpp"
#include "instruction.hpp"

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

    std::pair<i64, i64> part1()
    {
        std::unordered_map<std::string, Instruction> coordinates;

        for (const auto &line : input) {
            auto instruction = Instruction(line);

            coordinates[instruction.name] = instruction;
        }

        auto resolve_coordinates = [&](auto &self, const std::string &name) -> std::pair<i64, i64> {
            const auto &instruction = coordinates[name];

            switch (instruction.type) {
                case InstructionType::AT:
                    return {instruction.x, instruction.y};
                case InstructionType::FROM: {
                    auto [x1, y1] = self(self, instruction.name1);
                    return {x1 + instruction.x, y1 + instruction.y};
                }
                case InstructionType::BETWEEN: {
                    auto [x1, y1] = self(self, instruction.name1);
                    auto [x2, y2] = self(self, instruction.name2);
                    return {(x1 + x2) / 2, (y1 + y2) / 2};
                }
                default:
                    return {0, 0};
            }

            return {0, 0};
        };

        return resolve_coordinates(resolve_coordinates, "SHOVEL");
    }

    // Part 2: find the coordinates of the name X.
    //
    // X never appears as [name], only as [name1] (once: "KBH is +9,+9 from X"),
    // so following instructions forward like part 1 can't reach it. But many
    // names are defined more than once, and every instruction is an equation
    // that holds in both directions:
    //   AT:      P            = (x, y)
    //   FROM:    P - P1       = (x, y)
    //   BETWEEN: 2P - P1 - P2 = (0, 0)      (P = (P1 + P2) / 2, times 2)
    //
    // Solving one unknown at a time isn't enough: X depends on 624 of the 827
    // instructions, and some names are only fixed by several equations
    // together. So write every instruction as a row of a matrix and solve the
    // whole system at once with Gauss-Jordan elimination.
    //
    // x and y never mix (every coefficient applies to both the same way), so
    // they share one matrix and are simply two right-hand-side columns.
    //
    // There are more names (929) than equations (827), so many names have no
    // single answer. That's fine: the puzzle guarantees X does, and
    // elimination finds it either way.
    std::pair<i64, i64> part2()
    {
        std::vector<Instruction>             instructions;
        std::unordered_map<std::string, int> index; // name -> matrix column

        // Give each new name the next free column number.
        auto id = [&](const std::string &name) {
            return index.try_emplace(name, static_cast<int>(index.size())).first->second;
        };

        // Parse every line and register every name it mentions, including
        // names like X that only ever appear on the right-hand side.
        for (const auto &line : input) {
            auto &instruction = instructions.emplace_back(line);

            id(instruction.name);
            if (instruction.type != InstructionType::AT) {
                id(instruction.name1);
            }
            if (instruction.type == InstructionType::BETWEEN) {
                id(instruction.name2);
            }
        }

        // The test input has no X.
        if (!index.contains("X")) {
            return {-1, -1};
        }

        // Build the matrix: one row per instruction, one column per name, plus
        // two last columns for the right-hand side (x total, y total).
        //
        // Example: "KBH is +9,+9 from X" means KBH - X = (9, 9), so the row
        // has +1 in KBH's column, -1 in X's column, and 9, 9 at the end.
        // ("+=" instead of "=" so a name that appears twice in one line,
        // e.g. "A is between A and B", still gets the right coefficient.)
        size_t                           n = index.size();
        std::vector<std::vector<double>> m(instructions.size(), std::vector<double>(n + 2, 0.0));

        for (size_t i = 0; i < instructions.size(); ++i) {
            const auto &instruction = instructions[i];
            auto       &row         = m[i];

            switch (instruction.type) {
                case InstructionType::AT:
                    row[index[instruction.name]] = 1;
                    row[n]                       = instruction.x;
                    row[n + 1]                   = instruction.y;
                    break;
                case InstructionType::FROM:
                    row[index[instruction.name]] += 1;
                    row[index[instruction.name1]] -= 1;
                    row[n]     = instruction.x;
                    row[n + 1] = instruction.y;
                    break;
                case InstructionType::BETWEEN:
                    row[index[instruction.name]] += 2;
                    row[index[instruction.name1]] -= 1;
                    row[index[instruction.name2]] -= 1;
                    break;
            }
        }

        // Gauss-Jordan elimination. Go through the columns (names) one by one.
        // For each column, pick one row as the "pivot" row for that name, scale
        // it so the name's coefficient is 1, and subtract it from every other
        // row so that name disappears from them. At the end, each pivot row
        // says "this name = (x, y) + some multiple of the unpinned names".
        //
        // Rows 0..r-1 are already used as pivots; r is the next free row.
        // A column with no usable pivot is a name the equations can't pin
        // down (a "free" name); we just skip it.
        constexpr double eps      = 1e-9; // treat anything smaller as 0 (rounding noise)
        size_t           r        = 0;
        int              x_column = index["X"];
        size_t           x_row    = 0; // which row ends up as X's pivot row

        for (size_t c = 0; c < n && r < m.size(); ++c) {
            // Partial pivoting: among the unused rows, take the one with the
            // largest coefficient in this column. Dividing by a large number
            // keeps floating-point rounding errors small.
            size_t best = r;
            for (size_t i = r + 1; i < m.size(); ++i) {
                if (std::abs(m[i][c]) > std::abs(m[best][c])) {
                    best = i;
                }
            }
            // Every unused row has 0 here: this name is free, move on.
            if (std::abs(m[best][c]) < eps) {
                continue;
            }

            // Move the pivot row into position r.
            std::swap(m[r], m[best]);

            // Scale the pivot row so this name's coefficient becomes 1.
            double pivot = m[r][c];
            for (auto &v : m[r]) {
                v /= pivot;
            }

            // Remove this name from every other row (above and below) by
            // subtracting the right multiple of the pivot row. Columns left of
            // c are already 0 in the pivot row, so start at c.
            for (size_t i = 0; i < m.size(); ++i) {
                if (i != r && std::abs(m[i][c]) > eps) {
                    double factor = m[i][c];
                    for (size_t k = c; k < n + 2; ++k) {
                        m[i][k] -= factor * m[r][k];
                    }
                }
            }

            // Remember which row belongs to X.
            if (static_cast<int>(c) == x_column) {
                x_row = r;
            }
            ++r;
        }

        // X's row now reads X = (x, y) in its last two columns. In general a
        // row can still contain free names, but because X is uniquely
        // determined, all of those coefficients are 0 in X's row. Round to
        // undo tiny floating-point errors (e.g. 12187.0000000001).
        return {std::llround(m[x_row][n]), std::llround(m[x_row][n + 1])};
    }

private:
    std::vector<std::string> input;
};

#endif // SOLUTION_HPP