#include <print>

#include "solution.hpp"

int main(int argc, char *argv[])
{
    std::string filename = "data/input.txt";

    if (argc > 1) {
        filename = argv[1];
    }

    Solution solution(filename);

    std::print("Part 1: {}\n", solution.part1());
    std::print("Part 2: {}\n", solution.part2());

    return 0;
}