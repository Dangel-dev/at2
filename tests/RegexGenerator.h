#ifndef REGEXDFA_REGEXGENERATOR_H
#define REGEXDFA_REGEXGENERATOR_H

#include <random>
#include <string>

namespace regexDFA {
    class RegexGenerator {
        std::mt19937 rng;
        std::string alphabet;

    public:
        RegexGenerator(uint32_t seed = 42, const std::string& alph = "abc")
            : rng(seed), alphabet(alph) {}

        std::string generate(int maxDepth) {
            if (maxDepth <= 0) {
                return std::string(1, randomChar());
            }

            std::uniform_int_distribution<int> typeDist(0, 5);
            int type = typeDist(rng);

            switch (type) {
                case 0: // Char
                    return std::string(1, randomChar());
                case 1: // Concat
                    return generate(maxDepth - 1) + generate(maxDepth - 1);
                case 2: {
                    // Union
                    std::string left = generate(maxDepth - 1);
                    std::string right = generate(maxDepth - 1);
                    if (left.empty()) left = std::string(1, randomChar());
                    if (right.empty()) right = std::string(1, randomChar());
                    return left + "|" + right;
                }
                case 3: // Plus
                    return group(generate(maxDepth - 1)) + "+";
                case 4: // Option
                    return group(generate(maxDepth - 1)) + "?";
                case 5: {
                    // Repet
                    std::uniform_int_distribution<int> repDist(1, 3);
                    int min = repDist(rng);
                    int max = min + repDist(rng);
                    return group(generate(maxDepth - 1)) + "{" + std::to_string(min) + "," + std::to_string(max) + "}";
                }
            }
            return "a";
        }

    private:
        char randomChar() {
            if (alphabet.empty()) return 'a';
            std::uniform_int_distribution<int> dist(0, alphabet.size() - 1);
            return alphabet[dist(rng)];
        }

        std::string group(const std::string& s) {
            if (s.length() <= 1) return s;
            return "(" + s + ")";
        }
    };
}

#endif
