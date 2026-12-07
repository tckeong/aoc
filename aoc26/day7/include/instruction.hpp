#ifndef INSTRUCTION_HPP
#define INSTRUCTION_HPP

#include <ranges>
#include <string>
#include <vector>

enum class InstructionType { AT, FROM, BETWEEN };

struct Instruction {
    std::string     instruction;
    InstructionType type;
    std::string     name;
    std::string     name1;
    std::string     name2;
    int             x;
    int             y;

    Instruction() = default;
    Instruction(std::string instruction)
        : instruction(instruction)
    {
        parse();
    }

    // Formats (split on spaces):
    //   AT:      [name] is at [x],[y]
    //   FROM:    [name] is [x],[y] from [name1]
    //   BETWEEN: [name] is between [name1] and [name2]
    void parse()
    {
        auto words =
            std::views::split(instruction, ' ') | std::ranges::to<std::vector<std::string>>();

        // stoi accepts the explicit sign in offsets like "+17,-161".
        auto parse_xy = [this](const std::string &s) {
            auto comma = s.find(',');
            x          = std::stoi(s.substr(0, comma));
            y          = std::stoi(s.substr(comma + 1));
        };

        name = words[0];

        if (words[2] == "at") {
            type = InstructionType::AT;
            parse_xy(words[3]);
        } else if (words[2] == "between") {
            type  = InstructionType::BETWEEN;
            name1 = words[3];
            name2 = words[5];
        } else {
            type = InstructionType::FROM;
            parse_xy(words[2]);
            name1 = words[4];
        }
    }
};

#endif // INSTRUCTION_HPP