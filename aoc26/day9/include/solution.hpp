#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include <fstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <array>
#include <numeric>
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
        auto mainboard = input;

        int n = input.size();
        int m = input[0].size();

        partial_fill_mainboard(mainboard, n, m);

        i64 result = 0;

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                result += get_cell_score(mainboard, i, j);
            }
        }

        return result;
    }

    // Part 2: put a pipe in every non-'#' cell so that all the pipes form ONE
    // closed loop passing through every non-'#' cell, then score the board.
    //
    // Big picture
    //   Think of the board as cells plus the gaps between neighbouring cells.
    //   Each gap is a "connection" with one of three states:
    //     On      - a pipe runs through this gap
    //     Off     - no pipe runs through this gap
    //     Unknown - not decided yet
    //   A cell's piece is fully described by which of its 4 connections are
    //   On. For example '-' is left + right On, up + down Off.
    //
    //   Why not store one piece per cell like Part 1? While solving, we often
    //   know only part of a cell, e.g. "connects left, rest undecided". A char
    //   can't hold that, but one state per connection can.
    //
    // Steps (only forced moves, never a guess)
    //   1. Setup:  pipes already on the board fix their 4 connections, and
    //              '#' sets its connections to Off. Everything else starts
    //              Unknown.
    //   2. Rule A: every cell needs exactly 2 On connections (one way in, one
    //              way out). When the count leaves only one possibility, fill
    //              in that cell's Unknown connections.
    //   3. Rule B: the pipes must form ONE loop, so a smaller loop may never
    //              close. Turn Off any Unknown connection that would close one.
    //   4. Repeat steps 2 and 3 until a whole pass decides nothing new.
    //   5. Read each cell's 4 connections back as a piece, and score the
    //      board the same way as Part 1.
    //
    // Where union-find fits
    //   Union-find does not decide anything by itself. It is bookkeeping for
    //   Rule B: it remembers which cells are already joined by a chain of On
    //   connections. That turns "would this connection close a loop?" into a
    //   quick question: "are both cells already in the same chain?"
    //
    // Errors
    //   No step reports errors. On the puzzle inputs every connection gets
    //   decided. On an invalid board, or one that would need guessing,
    //   contradictions are skipped and leftover Unknowns are read as Off, so
    //   the result may be wrong instead of an error.
    i64 part2()
    {
        auto mainboard = input;

        int n = input.size();
        int m = input[0].size();

        // Step from a cell to its neighbour in direction dir:
        // 0 up, 1 right, 2 down, 3 left (same order as available_traces).
        constexpr int dx[] = {-1, 0, 1, 0};
        constexpr int dy[] = {0, 1, 0, -1};

        // ---- Storage: one state per connection ----
        // The connections are split into two grids:
        //   h[i][j] = connection between (i, j) and the cell to its right
        //   v[i][j] = connection between (i, j) and the cell below it
        //
        //   (0,0) --h[0][0]-- (0,1) --h[0][1]-- (0,2)
        //     |                 |                 |
        //   v[0][0]           v[0][1]           v[0][2]
        //     |                 |                 |
        //   (1,0) --h[1][0]-- (1,1) --h[1][1]-- (1,2)
        //
        // Both grids are n x m to keep indexing simple. The last column of h
        // and the last row of v have no real connection behind them, and
        // slot() never returns them. Everything starts Unknown.
        std::vector<std::vector<Side>> h(n, std::vector<Side>(m, Side::Unknown));
        std::vector<std::vector<Side>> v(n, std::vector<Side>(m, Side::Unknown));

        // slot(i, j, dir): "where is the connection on side dir of cell (i, j)
        // stored?" Lets the rest of the code think in terms of a cell and a
        // direction instead of h/v indices.
        //
        // Each connection is stored only once: "up from (i, j)" is the same
        // gap as "down from (i - 1, j)", so it lives in v[i - 1][j]. Likewise
        // "left from (i, j)" lives in h[i][j - 1]. For example, slot(1, 1, 0)
        // and slot(0, 1, 2) both return &v[0][1], so two neighbouring cells
        // always see the same value.
        //
        // Returns nullptr when that side leads off the board. Returns a
        // pointer (not a copy) so callers can both read and change the value.
        auto slot = [&](int i, int j, int dir) -> Side * {
            switch (dir) {
                case 0:
                    return i > 0 ? &v[i - 1][j] : nullptr;
                case 1:
                    return j < m - 1 ? &h[i][j] : nullptr;
                case 2:
                    return i < n - 1 ? &v[i][j] : nullptr;
                case 3:
                    return j > 0 ? &h[i][j - 1] : nullptr;
            }

            return nullptr;
        };

        // ---- Union-find: "which chain is this cell in?" ----
        // Used only by Rule B (and set()) to detect a loop closing too early.
        //
        // Every cell starts as its own group of size 1. Each time a connection
        // turns On, set() merges the groups of the two cells it joins. So two
        // cells are in the same group exactly when a path of On connections
        // links them.
        //
        //   parent[x]      a link from cell x towards its group's
        //                  representative (the "root"). A cell whose parent is
        //                  itself is a root.
        //   find(x)        follows parent links up to the root. Two cells are
        //                  in the same chain iff find() gives the same root.
        //   group_size[r]  number of cells in the group whose root is r (only
        //                  meaningful for roots).
        //   cells          number of non-'#' cells: the size the final loop
        //                  must reach.
        //
        // Cell (i, j) is numbered i * m + j so it fits in a flat array.
        int cells = 0;
        for (const auto &line : mainboard) {
            cells += std::count_if(line.begin(), line.end(), [](char c) { return c != '#'; });
        }

        std::vector<int> parent(n * m);
        std::vector<int> group_size(n * m, 1);
        std::iota(parent.begin(), parent.end(), 0);

        // parent[x] = parent[parent[x]] ("path halving") makes x skip one
        // level, so later find() calls are faster. It never changes which root
        // x belongs to.
        auto find = [&](int x) {
            while (parent[x] != x) {
                parent[x] = parent[parent[x]];
                x         = parent[x];
            }
            return x;
        };

        // ---- set(i, j, dir, value): the only way a connection changes ----
        // Setup, Rule A and Rule B all go through here, so the two pieces of
        // state (h/v and union-find) can never get out of step.
        //
        // What it does:
        //   1. Find the connection with slot().
        //   2. If it is still Unknown, write `value`.
        //   3. If `value` is On, the two cells are now joined, so merge their
        //      chains in union-find (parent[a] = b hangs one chain's root
        //      under the other's; group_size[b] grows by group_size[a]).
        //
        // Returns true only if the connection changed from Unknown to `value`.
        // The rules pass this up so the main loop knows whether to repeat.
        //
        // Returns false (nothing reported) when:
        //   - the side leads off the board (nothing is stored there),
        //   - the connection already holds `value`,
        //   - it is already decided the other way (the first decision wins),
        //   - turning it On joins two cells already in the same chain while
        //     that chain is not yet every cell, i.e. it would close a loop
        //     early. Note: the connection has already been written as On at
        //     that point; only the merge is skipped.
        // Valid puzzle boards never reach the last two cases, because every
        // forced move belongs to the one real loop.
        auto set = [&](int i, int j, int dir, Side value) -> bool {
            Side *s = slot(i, j, dir);

            if (s == nullptr) {
                return false;
            }

            if (*s == value) {
                return false;
            }

            if (*s != Side::Unknown) {
                return false;
            }

            *s = value;

            if (value == Side::On) {
                int a = find(i * m + j);
                int b = find((i + dx[dir]) * m + (j + dy[dir]));
                if (a == b) {
                    if (group_size[a] != cells) {
                        return false;
                    }
                } else {
                    parent[a] = b;
                    group_size[b] += group_size[a];
                }
            }

            return true;
        };

        // ---- Step 1: setup from the input ----
        //   '.'   leave all 4 connections Unknown
        //   '#'   set all 4 connections Off (no pipe may enter a '#')
        //   pipe  set each connection On or Off from the piece's openings in
        //         available_traces; going through set() also joins the
        //         pipe's cells in union-find
        //   any other character is skipped, i.e. treated like '.'
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                char cell = mainboard[i][j];

                if (cell == '.') {
                    continue;
                }

                if (cell == '#') {
                    for (int dir = 0; dir < 4; dir++) {
                        set(i, j, dir, Side::Off);
                    }
                    continue;
                }

                auto it = available_traces.find(cell);
                if (it == available_traces.end()) {
                    continue;
                }

                for (int dir = 0; dir < 4; dir++) {
                    set(i, j, dir, it->second[dir] ? Side::On : Side::Off);
                }
            }
        }

        // ---- Step 2: Rule A, "every cell has exactly 2 On connections" ----
        // Each cell lies on the loop exactly once: one way in, one way out.
        // Count the cell's On and Unknown connections (Off and off-board
        // sides don't count), then:
        //
        //   On  Unknown   meaning                          action
        //   2   1+        piece is complete                Unknowns -> Off
        //   1   1         only one way left to go          Unknown  -> On
        //   0   2         both remaining sides are needed  Unknowns -> On
        //   1   2-3       more than one choice             wait
        //   0   3-4       more than one choice             wait
        //   On > 2, or On + Unknown < 2: can't happen on a valid board; skipped
        //
        // Example: a corner cell has 2 off-board sides, so it starts as
        // 0 On + 2 Unknown, and both remaining sides become On.
        //
        // Returns true if any connection changed.
        auto rule_a = [&](int i, int j) -> bool {
            int on      = 0;
            int unknown = 0;

            for (int dir = 0; dir < 4; dir++) {
                Side *s = slot(i, j, dir);

                if (s != nullptr && *s == Side::On) {
                    on++;
                } else if (s != nullptr && *s == Side::Unknown) {
                    unknown++;
                }
            }

            if (on > 2 || on + unknown < 2) {
                return false;
            }
            if (unknown == 0) {
                return false;
            }

            // on == 2: the rest must be Off. on + unknown == 2: all must be On.
            Side fill = Side::Unknown;

            if (on == 2) {
                fill = Side::Off;
            } else if (on + unknown == 2) {
                fill = Side::On;
            } else {
                return false;
            }

            bool changed = false;
            for (int dir = 0; dir < 4; dir++) {
                Side *s = slot(i, j, dir);

                if (s != nullptr && *s == Side::Unknown) {
                    changed |= set(i, j, dir, fill);
                }
            }

            return changed;
        };

        // ---- Step 3: Rule B, "never close a loop early" ----
        // Look at the Unknown connection on side `dir` of (i, j). If both of
        // its cells are already in the same chain, turning it On would close
        // a loop. That is only allowed for the final loop, which contains
        // every cell. Otherwise it must be Off.
        //
        //   F - 7
        //   |   |       '?' sits next to both ends of one chain.
        //   L - ?       Joining them closes a 4-cell loop, so if the board
        //               has more cells than that, the gap must be Off.
        //
        // Why it's needed: Rule A only looks at one cell at a time and can't
        // see that a move closes a loop somewhere else. Without Rule B the
        // solver gets stuck and would have to guess.
        //
        // Returns true if the connection changed.
        auto rule_b = [&](int i, int j, int dir) -> bool {
            Side *s = slot(i, j, dir);

            if (s == nullptr || *s != Side::Unknown) {
                return false;
            }

            int a = find(i * m + j);
            int b = find((i + dx[dir]) * m + (j + dy[dir]));

            if (a == b && group_size[a] != cells) {
                return set(i, j, dir, Side::Off);
            }

            return false;
        };

        // ---- Step 4: repeat Rules A and B until nothing changes ----
        // Deciding one connection can let a rule decide something at a
        // neighbour, so keep sweeping the board until a whole pass changes
        // nothing (same idea as partial_fill_mainboard in Part 1).
        // This always ends: each change turns an Unknown into On or Off and
        // never back, so there are at most (number of connections) changes.
        bool changed = true;
        while (changed) {
            changed = false;

            for (int i = 0; i < n; i++) {
                for (int j = 0; j < m; j++) {
                    if (mainboard[i][j] == '#') {
                        continue;
                    }
                    changed |= rule_a(i, j);
                    // right and down only, so each connection is checked once
                    changed |= rule_b(i, j, 1);
                    changed |= rule_b(i, j, 2);
                }
            }
        }

        // ---- Step 5: turn connections back into pieces ----
        // For each cell, build its 4 openings {up, right, down, left} from its
        // connections, then find the piece in available_traces with exactly
        // those openings and write it into mainboard.
        //
        // On a valid board every connection is decided by now. If one is
        // still Unknown, it is read as closed; if the result then matches no
        // piece, the cell keeps its input character and scores 0.
        //
        // There is no separate "is it one loop?" check: on a valid board,
        // Rule B and set() never let a loop close before it covers every cell.
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                if (mainboard[i][j] == '#') {
                    continue;
                }

                std::array<i64, 4> open{};

                for (int dir = 0; dir < 4; dir++) {
                    Side *s = slot(i, j, dir);
                    if (s != nullptr && *s == Side::Unknown) {
                        continue; // should never happen on a valid board
                    }

                    open[dir] = s != nullptr && *s == Side::On;
                }

                for (const auto &[pattern, availability] : available_traces) {
                    if (availability == open) {
                        mainboard[i][j] = pattern;
                    }
                }
            }
        }

        i64 result = 0;

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                result += get_cell_score(mainboard, i, j);
            }
        }

        return result;
    }

private:
    std::vector<std::string> input;
    // 'pattern' : {up, right, down, left}
    std::unordered_map<char, std::array<i64, 4>> available_traces = {
        {'|', {1, 0, 1, 0}}, {'-', {0, 1, 0, 1}}, {'F', {0, 1, 1, 0}},
        {'7', {0, 0, 1, 1}}, {'L', {1, 1, 0, 0}}, {'J', {1, 0, 0, 1}}};
    enum class Side { On, Off, Unknown };

    void partial_fill_mainboard(std::vector<std::string> &mainboard, int n, int m)
    {
        bool changed = true;

        while (changed) {
            changed = false;

            for (int i = 0; i < n; i++) {
                for (int j = 0; j < m; j++) {
                    if (mainboard[i][j] == '.') {
                        mainboard[i][j] = get_trace(mainboard, i, j);

                        if (mainboard[i][j] != '.') {
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    // up: 0, right: 1, down: 2, left: 3
    Side side_states(const std::vector<std::string> &mainboard, int i, int j, int dir)
    {
        constexpr int dx[] = {-1, 0, 1, 0};
        constexpr int dy[] = {0, 1, 0, -1};

        int x = i + dx[dir];
        int y = j + dy[dir];

        if (x < 0 || x >= static_cast<int>(mainboard.size()) || y < 0 ||
            y >= static_cast<int>(mainboard[0].size())) {
            return Side::Off;
        }

        char cell = mainboard[x][y];
        if (cell == '.') {
            return Side::Unknown;
        }

        auto it = available_traces.find(cell);
        if (it == available_traces.end()) {
            return Side::Off;
        }

        // check if the opposite side of the neighboring cell is available
        return it->second[(dir + 2) % 4] ? Side::On : Side::Off;
    }

    char get_trace(const std::vector<std::string> &mainboard, int i, int j)
    {
        std::array<Side, 4> sides;
        for (int dir = 0; dir < 4; dir++) {
            sides[dir] = side_states(mainboard, i, j, dir);
        }

        char found = '.';
        int  fits  = 0;

        for (const auto &[pattern, availability] : available_traces) {
            bool matches = true;

            for (int dir = 0; dir < 4; dir++) {
                if ((sides[dir] == Side::On && !availability[dir]) ||
                    (sides[dir] == Side::Off && availability[dir])) {
                    matches = false;
                    break;
                }
            }

            if (matches) {
                found = pattern;
                fits++;
            }
        }

        return fits == 1 ? found : '.';
    }

    i64 get_cell_score(const std::vector<std::string> &mainboard, int i, int j)
    {
        i64 score = i + 1 + 1000 * j;

        switch (mainboard[i][j]) {
            case '|':
                score *= 2;
                break;
            case '-':
                score *= 3;
                break;
            case 'F':
                score *= 5;
                break;
            case '7':
                score *= 7;
                break;
            case 'L':
                score *= 11;
                break;
            case 'J':
                score *= 13;
                break;
            default:
                score = 0;
                break;
        }

        return score;
    }
};

#endif // SOLUTION_HPP