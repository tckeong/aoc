#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <vector>
#include <string>
#include <ranges>

#include "generator.hpp"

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

    std::string part1()
    {
        std::vector<std::string> input0 =
            input[0] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        std::string seed = input0[1];

        std::vector<std::string> input1 =
            input[1] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        size_t password_start = std::stoi(input1[2]);

        std::vector<std::string> input2 =
            input[2] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        size_t password_length = std::stoi(input2[2]);

        Generator   generator(seed);
        std::string value = generator.generate(password_start + password_length);

        std::string password = value.substr(password_start - 1, password_length);

        return password;
    }

    std::string part2()
    {
        std::vector<std::string> input0 =
            input[0] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        std::string seed = input0[1];

        std::vector<std::string> input1 =
            input[1] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        size_t password_start = std::stoi(input1[2]);
        password_start += 100000000000000;

        std::vector<std::string> input2 =
            input[2] | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
        size_t password_length = std::stoi(input2[2]);

        Generator   generator(seed);
        std::string password = "";

        for (size_t i = 0; i < password_length; i++) {
            password += generator.char_at(password_start + i - 1);
        }

        return password;
    }

private:
    std::vector<std::string> input;
};

#endif // SOLUTION_HPP