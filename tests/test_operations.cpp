#include <gtest/gtest.h>
#include "regexDFA/Parser.h"
#include "regexDFA/DFA.h"
#include "regexDFA/Graphviz.h"

using namespace regexDFA;

// Хелпер для полной проверки строки
bool checkMatch(const DFA& dfa, const std::string& text) {
    int state = dfa.getStartState();
    for (char c : text) {
        state = dfa.nextState(state, c);
        if (state == -1) return false;
    }
    return dfa.isAccepting(state);
}

TEST(OperationsTest, Invert) {
    bool hasCapture = false;
    Parser p("ab");
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    dfa.minimize();
    
    EXPECT_TRUE(checkMatch(dfa, "ab"));
    EXPECT_FALSE(checkMatch(dfa, "a"));
    EXPECT_FALSE(checkMatch(dfa, "abc"));
    EXPECT_FALSE(checkMatch(dfa, ""));
    
    // Инвертируем
    dfa.invert();
    dfa.minimize(); // Можно минимизировать инвертированный автомат
    
    // Теперь всё должно быть наоборот
    EXPECT_FALSE(checkMatch(dfa, "ab"));
    EXPECT_TRUE(checkMatch(dfa, "a"));
    EXPECT_TRUE(checkMatch(dfa, "abc"));
    EXPECT_TRUE(checkMatch(dfa, ""));
    EXPECT_TRUE(checkMatch(dfa, "b"));
}

TEST(OperationsTest, Intersect) {
    bool hasCapture = false;
    
    // DFA 1: Строки, начинающиеся на 'a'
    Parser p1("a.+");
    auto ast1 = p1.parse(hasCapture);
    DFA dfa1(ast1);
    
    // DFA 2: Строки, заканчивающиеся на 'b'
    Parser p2(".+b");
    auto ast2 = p2.parse(hasCapture);
    DFA dfa2(ast2);
    
    // Пересечение: Начинается на 'a' И заканчивается на 'b' (например, "ab", "a.b", "axxxb")
    DFA intersection = dfa1.intersectWith(dfa2);
    intersection.minimize();
    
    Graphviz::exportToFile("dfa_intersect.dot", intersection.dumpDot());
    
    EXPECT_TRUE(checkMatch(intersection, "ab"));
    EXPECT_TRUE(checkMatch(intersection, "axb"));
    EXPECT_TRUE(checkMatch(intersection, "axyzb"));
    
    EXPECT_FALSE(checkMatch(intersection, "a")); // Не заканчивается на b
    EXPECT_FALSE(checkMatch(intersection, "b")); // Не начинается на a
    EXPECT_FALSE(checkMatch(intersection, "aba")); // Заканчивается на a
    EXPECT_FALSE(checkMatch(intersection, "xab")); // Начинается на x
}

TEST(OperationsTest, IntersectDisjoint) {
    bool hasCapture = false;
    Parser p1("a+");
    auto ast1 = p1.parse(hasCapture);
    DFA dfa1(ast1);
    
    Parser p2("b+");
    auto ast2 = p2.parse(hasCapture);
    DFA dfa2(ast2);
    
    DFA intersection = dfa1.intersectWith(dfa2);
    intersection.minimize();
    
    // Пересечение "только a" и "только b" должно быть пустым языком
    EXPECT_FALSE(checkMatch(intersection, ""));
    EXPECT_FALSE(checkMatch(intersection, "a"));
    EXPECT_FALSE(checkMatch(intersection, "b"));
    EXPECT_FALSE(checkMatch(intersection, "ab"));
}

TEST(OperationsTest, SetDifference) {
    bool hasCapture = false;
    // Язык A: любые строки, начинающиеся на 'a'
    Parser p1("a.{0,}");
    auto ast1 = p1.parse(hasCapture);
    DFA dfaA(ast1);
    
    // Язык B: любые строки, заканчивающиеся на 'b'
    Parser p2(".{0,}b");
    auto ast2 = p2.parse(hasCapture);
    DFA dfaB(ast2);
    
    // Хотим: Начинаются на 'a', НО НЕ заканчиваются на 'b'
    // Это A intersect (!B)
    dfaB.invert();
    DFA diff = dfaA.intersectWith(dfaB);
    diff.minimize();
    
    EXPECT_TRUE(checkMatch(diff, "a"));
    EXPECT_TRUE(checkMatch(diff, "ac"));
    EXPECT_TRUE(checkMatch(diff, "a...x"));
    
    EXPECT_FALSE(checkMatch(diff, "ab")); // начинается на a, но заканчивается на b! (исключено)
    EXPECT_FALSE(checkMatch(diff, "axxxb"));
    EXPECT_FALSE(checkMatch(diff, "b")); // не начинается на a
}

#include <regex>
#include <random>

TEST(OperationsTest, IntersectFuzzing) {
    bool hasCapture = false;
    
    std::string pat1 = "a?b+c{0,}";
    std::string pat2 = ".+b.+"; // содержит минимум 1 'b' не на краях (но 'b' может быть и несколько)
    // Из-за того, что std::regex_match проверяет полное совпадение, 
    // ".+b.+" означает "любой символ(ы), затем b, затем любой символ(ы)".
    
    Parser p1(pat1);
    DFA dfa1(p1.parse(hasCapture));
    
    Parser p2(pat2);
    DFA dfa2(p2.parse(hasCapture));
    
    DFA intersection = dfa1.intersectWith(dfa2);
    intersection.minimize();
    
    std::regex std_regex1(pat1);
    std::regex std_regex2(pat2);
    
    std::mt19937 rng(1337);
    std::uniform_int_distribution<int> lenDist(0, 10);
    std::string alphabet = "abcde";
    std::uniform_int_distribution<int> charDist(0, alphabet.size() - 1);
    
    for (int i = 0; i < 2000; ++i) {
        int len = lenDist(rng);
        std::string s;
        for (int j = 0; j < len; ++j) {
            s += alphabet[charDist(rng)];
        }
        
        bool expected = std::regex_match(s, std_regex1) && std::regex_match(s, std_regex2);
        bool actual = checkMatch(intersection, s);
        
        EXPECT_EQ(actual, expected) << "Failed intersection fuzz on string: '" << s << "'";
    }
}
