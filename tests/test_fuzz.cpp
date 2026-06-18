#include <gtest/gtest.h>
#include <regex>
#include <random>
#include <string>
#include "regexDFA/Parser.h"
#include "regexDFA/DFA.h"

using namespace regexDFA;

// Функция для прогона строки через ДКА
bool dfaMatchFull(const DFA& dfa, const std::string& text) {
    int state = dfa.getStartState();
    for (char c : text) {
        state = dfa.nextState(state, c);
        if (state == -1) return false;
    }
    return dfa.isAccepting(state);
}

// Универсальная функция для фаззинга:
// Сравниваем результат нашего ДКА с эталонным std::regex
void runFuzzTest(const std::string& pattern, const std::string& alphabet, int numTests, int maxLength) {
    bool hasCapture = false;
    Parser p(pattern);
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    DFA dfaMin = dfa; // Копируем ДКА, используем дефолтный конструктор копирования
    dfaMin.minimize();
    
    // std::regex_match по умолчанию требует совпадения всей строки, как и наш ДКА с EndNode
    std::regex std_regex(pattern); 
    
    std::mt19937 rng(42); // Фиксированный сид для воспроизводимости
    std::uniform_int_distribution<int> lenDist(0, maxLength);
    std::uniform_int_distribution<int> charDist(0, alphabet.size() - 1);
    
    for (int i = 0; i < numTests; ++i) {
        int len = lenDist(rng);
        std::string s;
        for (int j = 0; j < len; ++j) {
            s += alphabet[charDist(rng)];
        }
        
        bool expected = std::regex_match(s, std_regex);
        bool actualUnminimized = dfaMatchFull(dfa, s);
        bool actualMinimized = dfaMatchFull(dfaMin, s);
        
        EXPECT_EQ(actualUnminimized, expected) << "Failed on unminimized for string: '" << s << "' pattern: " << pattern;
        EXPECT_EQ(actualMinimized, expected) << "Failed on minimized for string: '" << s << "' pattern: " << pattern;
    }
}


void runInvertFuzzTest(const std::string& pattern, const std::string& alphabet, int numTests, int maxLength) {
    bool hasCapture = false;
    Parser p(pattern);
    auto ast = p.parse(hasCapture);

    // Исходный ДКА
    DFA dfa(ast);

    // Инвертируем его
    dfa.invert();
    dfa.minimize(); // Минимизируем для чистоты эксперимента

    std::regex std_regex(pattern);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> lenDist(0, maxLength);
    std::uniform_int_distribution<int> charDist(0, alphabet.size() - 1);

    for (int i = 0; i < numTests; ++i) {
        int len = lenDist(rng);
        std::string s;
        for (int j = 0; j < len; ++j) {
            s += alphabet[charDist(rng)];
        }

        // Логика теста:
        // Если dfa (инвертированный) принимает строку s,
        // то исходный regex должен принимать строку reverse(s).

        std::string rev_s = s;
        std::reverse(rev_s.begin(), rev_s.end());

        bool expected = std::regex_match(rev_s, std_regex);
        auto checkM = [&](const DFA& d, const std::string& str) -> bool {
            int state = d.getStartState();
            for (char c : str) {
                state = d.nextState(state, c);
                if (state == -1) return false;
            }
            return d.isAccepting(state);
        };
        bool actual = checkM(dfa, s);


        EXPECT_EQ(actual, expected)
            << "Invert Fuzz Failed!" << std::endl
            << "Pattern: " << pattern << std::endl
            << "String s: '" << s << "'" << std::endl
            << "Reversed s: '" << rev_s << "'" << std::endl
            << "Expected (regex_match(rev_s)): " << (expected ? "true" : "false")
            << " Actual: " << (actual ? "true" : "false");
    }
}

TEST(FuzzTest, BasicOrConcat) {
    runFuzzTest("a(b|c)d", "abcd", 1000, 10);
}

TEST(FuzzTest, PlusAndOptional) {
    runFuzzTest("a+b?c+", "abc", 2000, 15);
}

TEST(FuzzTest, Repetitions) {
    runFuzzTest("a{2,4}b", "ab", 1000, 8);
}

TEST(FuzzTest, ComplexCombination) {
    // Включаем точку, или, позитивное замыкание и опциональную часть
    runFuzzTest("(a|b)+.c{1,3}d?", "abcd", 5000, 15);
}

TEST(FuzzTest, ManyAlternations) {
    runFuzzTest("a|b|c|d|e", "abcdef", 1000, 5);
}

TEST(FuzzTest, GroupingsWithPlus) {
    runFuzzTest("(a|b)+(c|d)+", "abcd", 2000, 10);
}

TEST(FuzzTest, EmptyMatches) {
    runFuzzTest("a?b?", "ab", 500, 5);
}

TEST(FuzzTest, NestedGroups) {
    runFuzzTest("(a(b|c)d)+", "abcd", 2000, 15);
}

TEST(FuzzTest, ExtremeOptionals) {
    runFuzzTest("a?b?c?d?e?", "abcde", 2000, 10);
}

TEST(FuzzTest, OverlappingAlternations) {
    runFuzzTest("(ab|abc)+", "abc", 2000, 12);
}

TEST(FuzzTest, ExponentialDFA_Warning) {

    runFuzzTest("((a|b)+)?a(a|b){2}", "ab", 5000, 10);
}

TEST(FuzzTest, InterleavedDots) {
    runFuzzTest("a.b.c", "abcx", 2000, 8);
}

TEST(FuzzTest, ComplexRepetitions) {
    runFuzzTest("(a|b){2,3}c{1,2}", "abc", 3000, 8);
}

TEST(FuzzTest, InvertFuzzing1) {
    runInvertFuzzTest("(a|b)c(d|e)+", "abcdef", 1000, 8);
}
TEST(FuzzTest, InvertFuzzing2) {
    runInvertFuzzTest("((a|b)+)?c", "abcd", 1000, 8);
}
TEST(FuzzTest, InvertFuzzing3) {
    runInvertFuzzTest("a+b+(c?)", "abcd", 1000, 8);
}

