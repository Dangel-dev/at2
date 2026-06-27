#include <gtest/gtest.h>
#include "regexDFA/Regex.h"

using namespace regexDFA;

// ================== fullMatch (ДКА) ==================

TEST(SearchTest, FullMatchSimple) {
    Regex re("abc");
    EXPECT_TRUE(re.fullMatch("abc"));
    EXPECT_FALSE(re.fullMatch("ab"));
    EXPECT_FALSE(re.fullMatch("abcd"));
    EXPECT_FALSE(re.fullMatch(""));
}

TEST(SearchTest, FullMatchPlus) {
    Regex re("a+b");
    EXPECT_TRUE(re.fullMatch("ab"));
    EXPECT_TRUE(re.fullMatch("aab"));
    EXPECT_TRUE(re.fullMatch("aaab"));
    EXPECT_FALSE(re.fullMatch("b"));
    EXPECT_FALSE(re.fullMatch("a"));
}

TEST(SearchTest, FullMatchOptional) {
    Regex re("colou?r");
    EXPECT_TRUE(re.fullMatch("color"));
    EXPECT_TRUE(re.fullMatch("colour"));
    EXPECT_FALSE(re.fullMatch("colouur"));
}

TEST(SearchTest, FullMatchDot) {
    Regex re("a.c");
    EXPECT_TRUE(re.fullMatch("abc"));
    EXPECT_TRUE(re.fullMatch("axc"));
    EXPECT_TRUE(re.fullMatch("a c"));
    EXPECT_FALSE(re.fullMatch("ac"));
    EXPECT_FALSE(re.fullMatch("abbc"));
}

TEST(SearchTest, FullMatchRepetition) {
    Regex re("a{2,4}");
    EXPECT_FALSE(re.fullMatch("a"));
    EXPECT_TRUE(re.fullMatch("aa"));
    EXPECT_TRUE(re.fullMatch("aaa"));
    EXPECT_TRUE(re.fullMatch("aaaa"));
    EXPECT_FALSE(re.fullMatch("aaaaa"));
}

// ================== search (ДКА — подстрока) ==================

TEST(SearchTest, SearchSubstring) {
    Regex re("abc");
    EXPECT_TRUE(re.search("xxxabcyyy"));
    EXPECT_TRUE(re.search("abc"));
    EXPECT_FALSE(re.search("abx"));
}

TEST(SearchTest, SearchWithMatch) {
    Regex re("a+b");
    Match m;
    EXPECT_TRUE(re.search("xxxaabyyy", m));
    EXPECT_TRUE(m.isMatch);
    EXPECT_EQ(m.startPos, 3);
    EXPECT_EQ(m.length, 3); // "aab"
}

TEST(SearchTest, SearchEmptyOptional) {
    Regex re("a?");
    EXPECT_TRUE(re.search(""));
    EXPECT_TRUE(re.search("a"));
    EXPECT_TRUE(re.search("b"));
}

// ================== search с группами захвата (Pike VM) ==================

TEST(SearchTest, CaptureSimple) {
    Regex re("a(<word>b+)c");
    Match m;
    EXPECT_TRUE(re.search("abbc", m));
    EXPECT_TRUE(m.isMatch);
    EXPECT_EQ(m.startPos, 0);
    EXPECT_EQ(m.length, 4);
    
    auto group = m["word"];
    EXPECT_EQ(group.first, 1);  // 'b' начинается с индекса 1
    EXPECT_EQ(group.second, 3); // 'bb' заканчивается перед индексом 3
}

TEST(SearchTest, CaptureInSubstring) {
    Regex re("(<digits>.+)abc");
    Match m;
    EXPECT_TRUE(re.search("xxx123abcyyy", m));
    EXPECT_TRUE(m.isMatch);
}

TEST(SearchTest, CaptureMultipleGroups) {
    Regex re("(<first>a+)(<second>b+)");
    Match m;
    EXPECT_TRUE(re.search("aaabbb", m));
    EXPECT_TRUE(m.isMatch);
    
    auto g1 = m["first"];
    auto g2 = m["second"];
    EXPECT_EQ(g1.first, 0);
    EXPECT_EQ(g1.second, 3); // "aaa"
    EXPECT_EQ(g2.first, 3);
    EXPECT_EQ(g2.second, 6); // "bbb"
}

TEST(SearchTest, CaptureGreedy) {
    Regex re("(a+)(<g>a+)");
    Match m;
    EXPECT_TRUE(re.search("aaaaaaa", m));
    EXPECT_TRUE(m.isMatch);
    
    auto g = m["g"];
    EXPECT_EQ(g.first, 6);
    EXPECT_EQ(g.second, 7); 
}


TEST(SearchTest, RegexInvert) {
    Regex inv = Regex::invert("abc");
    EXPECT_TRUE(inv.fullMatch("cba"));
    EXPECT_FALSE(inv.fullMatch("cdba"));
    EXPECT_FALSE(inv.fullMatch("cda"));
    EXPECT_FALSE(inv.fullMatch(""));
    EXPECT_FALSE(inv.fullMatch("abc"));
}

TEST(SearchTest, RegexIntersect) {
    // Пересечение "a+" и "(a|b)+" — только строки из одних 'a'
    Regex inter = Regex::intersect("a+", "(a|b)+");
    EXPECT_TRUE(inter.fullMatch("a"));
    EXPECT_TRUE(inter.fullMatch("aaa"));
    EXPECT_FALSE(inter.fullMatch("ab"));
    EXPECT_FALSE(inter.fullMatch("b"));
    EXPECT_FALSE(inter.fullMatch(""));
}

#include <random>
#include <regex>

TEST(SearchTest, FuzzSearchConsistency) {
    // Если fullMatch(text) == true, то search(text) тоже должен быть true
    // И позиция match должна покрывать всю строку
    std::string patterns[] = {"a+b?c+", "(a|b){2,3}", "x.y"};
    std::string alphabet = "abcxy";
    std::mt19937 rng(777);
    std::uniform_int_distribution<int> lenDist(0, 8);
    std::uniform_int_distribution<int> charDist(0, alphabet.size() - 1);
    
    for (const auto& pat : patterns) {
        Regex re(pat);
        for (int i = 0; i < 1000; ++i) {
            int len = lenDist(rng);
            std::string s;
            for (int j = 0; j < len; ++j) s += alphabet[charDist(rng)];
            
            bool fm = re.fullMatch(s);
            bool sr = re.search(s);
            
            if (fm) {
                EXPECT_TRUE(sr) << "fullMatch=true but search=false for '" << s << "' pattern: " << pat;
            }
            
            // search может найти подстроку даже если fullMatch == false
            // но если search == false, то fullMatch точно false
            if (!sr) {
                EXPECT_FALSE(fm) << "search=false but fullMatch=true for '" << s << "' pattern: " << pat;
            }
        }
    }
}
