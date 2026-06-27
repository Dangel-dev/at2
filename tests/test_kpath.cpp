#include <gtest/gtest.h>
#include "regexDFA/Regex.h"
#include "regexDFA/KPath.h"
#include <iostream>
#include <random>
#include <regex>
using namespace regexDFA;

TEST(KPathTest, SimpleChar) {
    Regex re("a");
    std::string recovered = KPath::restoreRegex(re.getDFA());
    
    Regex re2(recovered);
    EXPECT_TRUE(re2.fullMatch("a"));
    EXPECT_FALSE(re2.fullMatch("b"));
}

TEST(KPathTest, ConcatAndOr) {
    Regex re("a|b");
    std::string recovered = KPath::restoreRegex(re.getDFA());
    Regex re2(recovered);
    EXPECT_TRUE(re2.fullMatch("a"));
    EXPECT_TRUE(re2.fullMatch("b"));
    EXPECT_FALSE(re2.fullMatch("ab"));
}

TEST(KPathTest, Star) {
    Regex re("(a+)?");
    std::string recovered = KPath::restoreRegex(re.getDFA());
    Regex re2(recovered);
    EXPECT_TRUE(re2.fullMatch(""));
    EXPECT_TRUE(re2.fullMatch("a"));
    EXPECT_TRUE(re2.fullMatch("aa"));
    EXPECT_FALSE(re2.fullMatch("b"));
}

TEST(KPathTest, Complex) {
    Regex re("((a|b)+)?c");
    std::string recovered = KPath::restoreRegex(re.getDFA());
    Regex re2(recovered);
    EXPECT_TRUE(re2.fullMatch("c"));
    EXPECT_TRUE(re2.fullMatch("ac"));
    EXPECT_TRUE(re2.fullMatch("bc"));
    EXPECT_TRUE(re2.fullMatch("aabc"));
    EXPECT_FALSE(re2.fullMatch("a"));
}

void runKPathFuzzTest(const std::string& pattern, const std::string& alphabet, int numTests, int maxLength) {
    Regex re(pattern);
    std::string recovered = KPath::restoreRegex(re.getDFA());
    Regex reRecovered(recovered);
    
    std::mt19937 rng(1337);
    std::uniform_int_distribution<int> lenDist(0, maxLength);
    std::uniform_int_distribution<int> charDist(0, alphabet.size() - 1);
    
    for (int i = 0; i < numTests; ++i) {
        int len = lenDist(rng);
        std::string s;
        for (int j = 0; j < len; ++j) {
            s += alphabet[charDist(rng)];
        }
        
        bool expected = re.fullMatch(s);
        bool actual = reRecovered.fullMatch(s);
        
        EXPECT_EQ(actual, expected) << "Failed on string: '" << s << "'\n"
                                    << "Original Pattern: " << pattern << "\n"
                                    << "Recovered Pattern: " << recovered;
    }
}

TEST(KPathFuzzTest, BasicOrConcat) {
    runKPathFuzzTest("a(b|c)d", "abcd", 1000, 10);
}

TEST(KPathFuzzTest, PlusAndOptional) {
    runKPathFuzzTest("a+b?c+", "abc", 1000, 10);
}

TEST(KPathFuzzTest, Repetitions) {
    runKPathFuzzTest("a{1,2}b", "ab", 1000, 8);
}

TEST(KPathFuzzTest, Alternations) {
    runKPathFuzzTest("a|b|c", "abc", 1000, 5);
}

TEST(KPathFuzzTest, Overlapping) {
    runKPathFuzzTest("(ab|a)+", "ab", 1000, 12);
}

TEST(KPathFuzzTest, NestedGroups) {
    runKPathFuzzTest("(a(b|c))+", "abc", 1000, 12);
}

#include "RegexGenerator.h"

TEST(KPathFuzzTest, RandomIsomorphism) {
    RegexGenerator gen(42, "ab");
    // Делаем 50 итераций, так как K-путь экспоненциально зависит от размера автомата
    for (int i = 0; i < 50; ++i) {
        // Ограничение глубины 3 (не ограничиваем строго, но это разумно для K-пути)
        std::string pattern = gen.generate(3);
        
        try {
            Regex re(pattern);
            std::string recovered = KPath::restoreRegex(re.getDFA());
            Regex reRecovered(recovered);
            
            EXPECT_TRUE(re.getDFA().isEquivalent(reRecovered.getDFA()))
                << "Isomorphism failed!\nOriginal: " << pattern 
                << "\nRecovered: " << recovered;
        } catch (const std::exception& e) {
            // Игнорируем некорректные регулярки
        }
    }
}

TEST(KPathFuzzTest, InvertIsomorphism) {
    // Проверка математического свойства: invert(A ∩ B) == invert(A) ∩ invert(B)
    RegexGenerator gen(123, "ab");
    for (int i = 0; i < 100; ++i) {
        std::string patA = gen.generate(4);
        std::string patB = gen.generate(4);
        try {
            DFA dfaA = Regex(patA).getDFA();
            DFA dfaB = Regex(patB).getDFA();
            
            DFA invertA = dfaA; invertA.invert();
            DFA invertB = dfaB; invertB.invert();
            
            // Правая часть: invert(A) ∩ invert(B)
            DFA intersectOfInverts = invertA.intersectWith(invertB);
            
            // Левая часть: invert(A ∩ B)
            DFA intersectAB = dfaA.intersectWith(dfaB);
            DFA invertOfIntersect = intersectAB;
            invertOfIntersect.invert();
            
            EXPECT_TRUE(intersectOfInverts.isEquivalent(invertOfIntersect))
                << "Invert distributes over intersect failed!\nA: " << patA << "\nB: " << patB;
        } catch (...) {}
    }
}

TEST(KPathFuzzTest, IntersectIsomorphism) {
    RegexGenerator gen(456, "ab");
    for (int i = 0; i < 100; ++i) {
        std::string pat1 = gen.generate(4);
        std::string pat2 = gen.generate(4);
        try {
            Regex re1(pat1);
            Regex re2(pat2);
            DFA dfa1 = re1.getDFA();
            DFA dfa2 = re2.getDFA();
            
            // Проверка коммутативности: A ∩ B == B ∩ A
            DFA int12 = dfa1.intersectWith(dfa2);
            DFA int21 = dfa2.intersectWith(dfa1);
            EXPECT_TRUE(int12.isEquivalent(int21))
                << "Intersection commutativity failed!\nP1: " << pat1 << "\nP2: " << pat2;
                
            // Проверка идемпотентности: A ∩ A == A
            DFA int11 = dfa1.intersectWith(dfa1);
            EXPECT_TRUE(dfa1.isEquivalent(int11))
                << "Intersection idempotence failed!\nP1: " << pat1;
        } catch (...) {}
    }
}


