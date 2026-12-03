#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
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
        int n = input.size();
        int m = input[0].size();

        int square_count = 0;

        for (int side = 1; side < std::min(n, m); side++) {
            for (int i = 0; i < n - side; i++) {
                for (int j = 0; j < m - side; j++) {
                    if (input[i][j] == '#' && input[i][j + side] == '#' &&
                        input[i + side][j] == '#' && input[i + side][j + side] == '#') {
                        square_count++;
                    }
                }
            }
        }

        return square_count;
    }

    i64 part2()
    {
        int n = input.size();
        int m = input[0].size();

        int square_count = 0;

        for (int side = 1; side < std::min(n, m); side++) {
            for (int rotation = 0; rotation < side; rotation++) {
                for (int i = 0; i < n - side; i++) {
                    for (int j = 0; j < m - side; j++) {
                        if (input[i][j + rotation] == '#' && input[i + rotation][j + side] == '#' &&
                            input[i + side][j + side - rotation] == '#' &&
                            input[i + side - rotation][j] == '#') {
                            square_count++;
                        }
                    }
                }
            }
        }

        return square_count;
    }

private:
    std::vector<std::string> input;
};

#endif // SOLUTION_HPP