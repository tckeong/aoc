#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <vector>
#include <string>
#include <map>

#include "types.hpp"
#include "instruction.hpp"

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
        i64 acc = 2026;

        for (auto &line : input) {
            ForwardInstruction instruction(line);
            acc = instruction.execute(acc);
        }

        return acc;
    }

    // Count the starting values that end at 2026.
    //
    // Running backwards from 2026 does not scale: undoing a conditional line can
    // give two earlier values, so the set of candidates roughly doubles at every
    // fold and the answer is ~1.4e14. Instead, run forwards from all starting
    // values at once and keep a count function
    //
    //     count(y) = how many starting values are at y after the lines so far,
    //
    // stored as a sorted list of non-overlapping segments with a constant count.
    // Each line cuts the number line at one threshold. Every existing segment
    // boundary ends up on exactly one side of it, so a line adds at most two new
    // boundaries and the list grows linearly with the number of lines instead
    // of doubling.
    i64 part2()
    {
        // +-1e18 stands in for +-infinity. Each line moves values by at most ~5e13,
        // so over the whole input the ends stay far away from 2026.
        constexpr i64        INF = 1'000'000'000'000'000'000;
        std::vector<Segment> segments{{-INF, INF, 1}}; // before any line, every value is its own start

        for (auto &line : input) {
            ForwardInstruction instruction(line);

            // Pieces can overlap, so add them up with a sweep:
            // the count goes up by c at lo and down by c at hi + 1.
            std::map<i64, i64> delta;
            for (auto &seg : segments) {
                for (auto &piece : instruction.apply(seg)) {
                    delta[piece.lo] += piece.count;
                    delta[piece.hi + 1] -= piece.count;
                }
            }

            // Walk the boundaries in order, keeping a running count, and turn it
            // back into non-overlapping segments. Values with count 0 cannot be
            // reached from any starting value, so they are left out.
            segments.clear();
            i64 count = 0; // count on [start, x - 1]
            i64 start = 0;

            for (auto [x, change] : delta) {
                if (count != 0) {
                    if (!segments.empty() && segments.back().count == count &&
                        segments.back().hi == start - 1) {
                        // Same count as the previous segment: extend it instead of adding
                        // a new one, so the list does not fill up with redundant boundaries.
                        segments.back().hi = x - 1;
                    } else {
                        segments.push_back({start, x - 1, count});
                    }
                }

                count += change;
                start = x;
            }
        }

        // After the last line, the count at 2026 is the number of starting values
        // that end there. If 2026 is in no segment, nothing reaches it.
        for (auto &seg : segments) {
            if (seg.lo <= 2026 && 2026 <= seg.hi) {
                return seg.count;
            }
        }

        return 0;
    }

private:
    std::vector<std::string> input;
};

#endif // SOLUTION_HPPs