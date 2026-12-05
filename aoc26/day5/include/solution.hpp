#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <vector>
#include <ranges>
#include <string>
#include <unordered_set>
#include <numeric>

#include "types.hpp"
#include "command.hpp"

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
        std::vector<std::string> commands =
            std::views::split(input[0], ' ') | std::ranges::to<std::vector<std::string>>();

        std::vector<std::string> all_possible_commands;

        for (int n = 1; n <= 3; n++) {
            auto commands_n = get_all_possible_commands(commands, n);
            all_possible_commands.insert(all_possible_commands.end(), commands_n.begin(),
                                         commands_n.end());
        }

        std::unordered_set<i64> value_set;
        i64                     result = 0;

        for (const auto &command : all_possible_commands) {
            Command cmd(command);
            i64     value = cmd.execute();

            if (!value_set.contains(value)) {
                value_set.insert(value);
                result += value;
            }
        }

        return result;
    }

    i64 part2()
    {
        std::vector<std::string> commands =
            std::views::split(input[0], ' ') | std::ranges::to<std::vector<std::string>>();

        std::unordered_set<i64> visited;

        for (size_t i = 0; i < commands.size(); i++) {
            dfs(commands, i, 0, visited);
        }

        return std::accumulate(visited.begin(), visited.end(), i64{0});
    }

private:
    std::vector<std::string> input;

    auto get_all_possible_commands(const std::vector<std::string> &commands, int n)
        -> std::vector<std::string>
    {
        std::vector<std::string> all_commands;

        get_commands(all_commands, commands, n, "");
        return all_commands;
    }

    void get_commands(std::vector<std::string>       &all_commands,
                      const std::vector<std::string> &commands, int n, std::string current_command)
    {
        if (n == 0) {
            all_commands.push_back(current_command);
            return;
        }

        for (const auto &command : commands) {
            get_commands(all_commands, commands, n - 1, current_command + command);
        }
    }

    void dfs(const std::vector<std::string> &commands, size_t index, i64 value,
             std::unordered_set<i64> &visited)
    {
        Command cmd(commands[index], value);
        value = cmd.execute();

        if (value == 0 || visited.contains(value) || value > 9999) {
            return;
        }

        visited.insert(value);

        for (size_t i = 0; i < commands.size(); i++) {
            dfs(commands, i, value, visited);
        }
    }
};

#endif // SOLUTION_HPP