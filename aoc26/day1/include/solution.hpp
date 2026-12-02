#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <utility>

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

        std::unordered_map<i32, i32> freq_map;

        for (const auto &line : input) {
            i32 freq = std::stoi(line);
            freq_map[freq]++;
        }

        std::vector<std::pair<i32, i32>> freq_vec(freq_map.begin(), freq_map.end());
        std::sort(freq_vec.begin(), freq_vec.end(),
                  [](const auto &a, const auto &b) { return a.second > b.second; });

        return freq_vec.size() >= 3 ? freq_vec[0].first * freq_vec[1].first * freq_vec[2].first : 0;
    }

    i64 part2()
    {

        std::unordered_map<i32, i32> freq_map;

        for (const auto &line : input) {
            i32 freq = std::stoi(line);
            freq_map[freq]++;
        }

        std::vector<std::pair<i32, i32>> freq_vec(freq_map.begin(), freq_map.end());
        std::sort(freq_vec.begin(), freq_vec.end(),
                  [](const auto &a, const auto &b) { return a.second > b.second; });

        auto n = freq_vec.size();

        return n >= 3 ? freq_vec[n - 1].first * freq_vec[n - 2].first * freq_vec[n - 3].first : 0;
    }

private:
    std::vector<std::string> input;
};

#endif // SOLUTION_HPP