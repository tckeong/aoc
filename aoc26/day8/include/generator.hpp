#ifndef GENERATOR_HPP
#define GENERATOR_HPP

#include <cmath>
#include <string>

class Generator
{
public:
    Generator(std::string seed)
        : seed(seed) {};

    std::string generate(size_t length)
    {
        std::string password = seed;

        for (int i = 0; password.size() <= length; i++) {
            for (int j = 0; j < i + 1; j++) {
                password += password[i + i - j];
            }
        }

        return password;
    }

    char char_at(size_t index)
    {
        const size_t n = seed.size();

        while (index >= n) {
            // Offset of index inside the generated part (after the seed).
            size_t k = index - n;

            // i (i + 1) / 2 = k => i^2 + i - 2k = 0 => i = (-1 + sqrt(1 + 8k)) / 2
            size_t i = (std::sqrt(8 * k + 1) - 1) / 2;

            // sqrt is floating point and can be off by one for large k.
            // Adjust i until i(i + 1) / 2 <= k < (i + 1)(i + 2) / 2 holds exactly.
            while (i * (i + 1) / 2 > k) { // block i starts after k: too high
                i--;
            }
            while ((i + 1) * (i + 2) / 2 <= k) { // block i + 1 starts at or before k: too low
                i++;
            }

            // m = k - i(i + 1) / 2 is the position inside block i. The m-th
            // character of block i was copied from index 2i - m.
            index = 2 * i - (k - i * (i + 1) / 2);
        }

        return seed[index];
    }

private:
    std::string seed;
};

#endif // GENERATOR_HPP