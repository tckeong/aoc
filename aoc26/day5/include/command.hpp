#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <cctype>
#include <optional>

#include "types.hpp"

class Command
{
public:
    Command(std::string line)
        : line(line),
          index(0),
          value(0) {};

    Command(std::string line, i64 initial_value)
        : line(line),
          index(0),
          value(initial_value) {};

    i64 execute()
    {
        while (index < line.size()) {
            auto parsed_type = parse();

            if (!parsed_type.has_value()) {
                index++; // skip invalid character

                advance_to_next_command();
                continue;
            }

            switch (parsed_type.value()) {
                case Type::Append:
                    append();
                    break;
                case Type::Multiply:
                    multiply();
                    break;
                case Type::Divide:
                    divide();
                    break;
                case Type::Replace:
                    replace();
                    break;
                case Type::Octal:
                    octal();
                    break;
                case Type::Backspace:
                    backspace();
                    break;
            }

            advance_to_next_command();
        }

        return value;
    }

private:
    std::string line;
    size_t      index; // index always points to '['
    i64         value;

    enum class Type { Append, Multiply, Divide, Replace, Octal, Backspace };

    std::optional<Type> parse()
    {
        if (index >= line.size() || line[index] != '[') {
            return std::nullopt;
        }

        if (std::isdigit(line[index + 1])) {
            for (size_t i = index + 1; i < line.size() && line[i] != ']'; i++) {
                if (line[i] == '-') {
                    return Type::Replace;
                }
            }

            return Type::Append;
        }

        if (line[index + 1] == '*') {
            return Type::Multiply;
        }

        if (line[index + 1] == '/') {
            return Type::Divide;
        }

        if (line[index + 1] == 'o') {
            return Type::Octal;
        }

        if (line[index + 1] == 'b') {
            return Type::Backspace;
        }

        return std::nullopt;
    }

    void advance_to_next_command()
    {
        while (index < line.size() && line[index] != '[') {
            index++;
        }
    }

    void append()
    {
        index++; // skip '['

        while (index < line.size() && line[index] != ']') {
            value = value * 10 + (line[index] - '0');
            index++;
        }
    }

    void multiply()
    {
        index += 2; // skip '[' and '*'

        i64 num = 0;
        while (index < line.size() && line[index] != ']') {
            num = num * 10 + (line[index] - '0');
            index++;
        }

        value *= num;
    }

    void divide()
    {
        index += 2; // skip '[' and '/'

        i64 num = 0;
        while (index < line.size() && line[index] != ']') {
            num = num * 10 + (line[index] - '0');
            index++;
        }

        value /= num;
    }

    void replace()
    {
        index++; // skip '['

        i64 old_num = 0;
        i64 new_num = 0;

        while (index < line.size() && line[index] != '-' && line[index] != ']') {
            old_num = old_num * 10 + (line[index] - '0');
            index++;
        }

        index += 2; // skip '-' and '>'

        while (index < line.size() && line[index] != ']') {
            new_num = new_num * 10 + (line[index] - '0');
            index++;
        }

        i64 new_value  = 0;
        i64 multiplier = 1;

        if (value == 0 && old_num == 0) {
            value = new_num;
            return;
        }

        while (value > 0) {
            i64 digit = value % 10;

            digit = (digit == old_num) ? new_num : digit;
            new_value += digit * multiplier;

            multiplier *= 10;
            value /= 10;
        }

        value = new_value;
    }

    void octal()
    {
        index++; // skip '['

        i64 new_value  = 0;
        i64 multiplier = 1;

        while (value > 0) {
            i64 digit = value % 8;

            new_value += digit * multiplier;

            multiplier *= 10;
            value /= 8;
        }

        value = new_value;
    }

    void backspace()
    {
        index++;
        value /= 10;
    }
};

#endif // COMMAND_HPP