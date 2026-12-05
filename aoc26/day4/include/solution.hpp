#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <unordered_set>
#include <vector>
#include <numeric>
#include <print>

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
        i64 sum = 0;

        for (const auto &s : input) {
            sum += get_shortest_sequence_length(s);
        }

        return sum;
    }

    i64 part2()
    {
        std::string s =
            std::accumulate(input.begin(), input.end(), std::string(""),
                            [](const std::string &a, const std::string &b) { return a + b; });

        return get_shortest_sequence_length(s);
    }

private:
    std::vector<std::string> input;

    int get_shortest_sequence_length(const std::string &s)
    {
        if (s.find('?') == std::string::npos) {
            return shortest_sequence_str(s).size();
        } else {
            return shortest_wildcard_sequence_str(s).size();
        }
    }

    std::vector<size_t> prefix_function(const std::string_view &s)
    {
        auto                n = s.size();
        std::vector<size_t> pi(n, 0);

        for (size_t i = 1; i < n; i++) {
            size_t j = pi[i - 1];

            while (j > 0 && s[i] != s[j]) {
                j = pi[j - 1];
            }

            if (s[i] == s[j]) {
                j++;
            }
            pi[i] = j;
        }

        return pi;
    }

    std::string_view shortest_sequence_str(const std::string_view &s)
    {
        if (s.empty()) {
            return s;
        }

        auto pi = prefix_function(s);
        auto p  = s.size() - pi.back();

        return s.substr(0, p);
    }

    std::optional<std::string> match_wildcard_sequence(const std::string_view &s, size_t p)
    {
        if (p == 0) {
            return std::nullopt;
        }

        std::string pattern(p, '?');

        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '?') {
                continue;
            }

            if (pattern[i % p] == '?') {
                pattern[i % p] = s[i];
            } else if (pattern[i % p] != s[i]) {
                return std::nullopt;
            }
        }

        return pattern;
    }

    std::string shortest_wildcard_sequence_str(const std::string_view &s)
    {
        for (size_t p = 1; p <= s.size(); p++) {
            if (auto pattern = match_wildcard_sequence(s, p)) {
                return pattern.value();
            }
        }

        return std::string(s);
    }
};

#endif // SOLUTION_HPP