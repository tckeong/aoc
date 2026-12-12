#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <stdexcept>
#include <vector>
#include <string>
#include <unordered_map>
#include <utility>

#include "types.hpp"
#include "room.hpp"
#include "block.hpp"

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

    // Shortest path from the left edge to the right edge of the fully expanded room.
    //
    // The full grid has side 19^10, far too big to build. Instead, reduce each room to the
    // distances between its four doors (a Block) and build those bottom up: first the bare
    // diagrams, then each template laid out as a grid of the blocks from the level below.
    i64 part1()
    {
        std::unordered_map<char, Room> rooms;
        char                           current = 0;
        for (auto &line : input) {
            if (line.starts_with("Room")) {
                current = line[6]; // Room "T":
            } else if (!line.empty()) {
                const bool diagram = line[0] == '#' || line[0] == '.';
                (diagram ? rooms[current].room_diagram : rooms[current].room_template)
                    .push_back(line);
            }
        }

        // A diagram is a grid of blocks too: crossing an open cell is free (the step between
        // cells costs 1), and crossing a wall is impossible.
        Block open{}, wall;
        for (auto &row : wall) {
            row.fill(INF);
        }

        std::unordered_map<char, Block> level;
        for (auto &[name, room] : rooms) {
            level[name] = compose(room.room_diagram, {{'.', open}, {'#', wall}});
        }

        // Start from the template of START_ROOM and expand it EXPANSIONS times, so templates
        // are applied EXPANSIONS + 1 times in total.
        for (int i = 0; i <= EXPANSIONS; ++i) {
            std::unordered_map<char, Block> next;
            for (auto &[name, room] : rooms) {
                next[name] = compose(room.room_template, level);
            }
            level = std::move(next);
        }

        const i64 best = level.at(START_ROOM)[West][East];
        if (best == INF) {
            throw std::runtime_error("no path from the left edge to the right edge");
        }
        return best;
    }

    i64 part2() { return 0; }

private:
    static constexpr char START_ROOM = 'T';
    static constexpr int  EXPANSIONS = 8;

    std::vector<std::string> input;
};

#endif // SOLUTION_HPP
