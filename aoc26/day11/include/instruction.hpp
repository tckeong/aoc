#ifndef INSTRUCTION_HPP
#define INSTRUCTION_HPP

#include <algorithm>
#include <functional>
#include <string>
#include <ranges>
#include <vector>

#include "types.hpp"

// A closed range of values [lo, hi] that all have the same count. Used by
// Solution::part2 to track every starting value at once without listing them.
struct Segment {
    i64 lo;
    i64 hi;
    i64 count; // how many starting values are at each y in [lo, hi]
};

class ForwardInstruction
{
public:
    ForwardInstruction(std::string line)
        : instruction_line(line)
    {
        parse_instruction();
    };

    i64 execute(i64 acc)
    {
        if (condition(acc)) {
            return action(acc);
        }

        return acc;
    };

    // The pieces seg turns into after this line. Where the condition is false the
    // values stay put; where it is true they are moved by action. action has slope
    // +1 or -1, so an interval maps to the interval between its mapped endpoints.
    std::vector<Segment> apply(const Segment &seg) const
    {
        std::vector<Segment> result;

        auto push_kept = [&](i64 lo, i64 hi) {
            if (lo <= hi) {
                result.push_back({lo, hi, seg.count});
            }
        };

        auto push_moved = [&](i64 lo, i64 hi) {
            if (lo <= hi) {
                i64 a = action(lo);
                i64 b = action(hi);
                result.push_back({std::min(a, b), std::max(a, b), seg.count});
            }
        };

        if (!has_condition) {
            push_moved(seg.lo, seg.hi);
        } else if (greater) { // fires when acc > threshold
            push_kept(seg.lo, std::min(seg.hi, threshold));
            push_moved(std::max(seg.lo, threshold + 1), seg.hi);
        } else { // fires when acc < threshold
            push_moved(seg.lo, std::min(seg.hi, threshold - 1));
            push_kept(std::max(seg.lo, threshold), seg.hi);
        }

        return result;
    };

private:
    std::string              instruction_line;
    std::function<i64(i64)>  action;
    std::function<bool(i64)> condition;
    // apply() needs the condition's boundary to split a segment, which the
    // condition lambda alone does not expose.
    bool                     has_condition = false;
    bool                     greater       = false; // true for "acc > threshold", false for "acc < threshold"
    i64                      threshold     = 0;

    void parse_instruction()
    {
        has_condition = instruction_line.find("if") != std::string::npos;
        auto parts =
            instruction_line | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();

        if (parts[2] == "acc") {
            auto num = std::stoll(parts[4]);

            if (parts[3] == "+") {
                action = [num](i64 acc) { return acc + num; };
            } else {
                action = [num](i64 acc) { return acc - num; };
            }
        } else {
            auto num = std::stoll(parts[2]);

            if (parts[1] == "+") {
                action = [num](i64 acc) { return acc + num; };
            } else {
                action = [num](i64 acc) { return num - acc; };
            }
        }

        if (has_condition) {
            greater   = parts[7] == ">";
            threshold = std::stoll(parts[8]);

            if (parts[7] == ">") {
                auto num  = std::stoll(parts[8]);
                condition = [num](i64 acc) { return acc > num; };
            } else {
                auto num  = std::stoll(parts[8]);
                condition = [num](i64 acc) { return acc < num; };
            }
        } else {
            condition = [](i64 _) { return true; };
        }
    };
};

#endif // INSTRUCTION_HPP