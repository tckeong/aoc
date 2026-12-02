#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <unordered_map>
#include <vector>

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
        std::string path      = input[0];
        int         distance  = 0;
        char        prev_char = 'r';

        for (auto &c : path) {
            distance += get_distance(prev_char, c);
            prev_char = c;
        }

        return distance;
    }

    i64 part2()
    {
        std::string                   path = input[0];
        std::unordered_map<char, i32> char_count;

        for (auto &c : path) {
            char_count[c]++;
        }

        std::string furthest_path  = "rvbgyo";
        std::string reordered_path = "";

        for (auto &c : furthest_path) {
            reordered_path += std::string(char_count[c], c);
        }

        int  distance  = 0;
        char prev_char = 'r';

        for (auto &c : reordered_path) {
            distance += get_distance(prev_char, c);
            prev_char = c;
        }

        return distance;
    }

private:
    std::vector<std::string>      input;
    std::unordered_map<char, i32> char_to_index = {{'r', 0}, {'o', 1}, {'y', 2},
                                                   {'g', 3}, {'b', 4}, {'v', 5}};
    const int                     path_length   = 6;

    i32 get_distance(char cur, char next)
    {
        if (cur == next) {
            return path_length;
        }

        i32 cur_index  = char_to_index[cur];
        i32 next_index = char_to_index[next] + path_length;

        return (next_index - cur_index) % path_length;
    }
};

#endif // SOLUTION_HPP