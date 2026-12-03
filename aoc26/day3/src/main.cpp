#include <iostream>

#include "solution.hpp"

int main(int argc, char *argv[])
{
    std::string filename = "data/input.txt";

    if (argc > 1) {
        filename = argv[1];
    }

    Solution solution(filename);

    std::cout << "Part 1: " << solution.part1() << std::endl;
    std::cout << "Part 2: " << solution.part2() << std::endl;

    return 0;
}