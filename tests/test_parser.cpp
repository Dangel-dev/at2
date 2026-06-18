#include <gtest/gtest.h>
#include "regexDFA/Parser.h"
#include "regexDFA/Graphviz.h"
#include <algorithm>
#include <cctype>

using namespace regexDFA;

static std::string sanitizeFileName(std::string name) {
    std::replace_if(name.begin(), name.end(), [](char c) {
        return !isalnum(c);
    }, '_');
    return name;
}

void testAndDump(const std::string& pattern, bool expectCapture = false) {
    bool hasCapture = false;
    Parser p(pattern);
    auto ast = p.parse(hasCapture);
    EXPECT_EQ(hasCapture, expectCapture);
    ASSERT_NE(ast, nullptr);
    
    std::string filename = "ast_" + sanitizeFileName(pattern) + ".dot";
    Graphviz::exportAST(filename, ast);
}

TEST(ParserTest, BasicParsing) {
    testAndDump("a|b+");
}

TEST(ParserTest, Escaping) {
    testAndDump("&|&+");
}

TEST(ParserTest, RepetitionUnfolding) {
    testAndDump("a{2,3}");
}

TEST(ParserTest, CaptureGroup) {
    testAndDump("a(<group>b+)c", true);
}

TEST(ParserTest, ErrorHandling) {
    bool hasCapture = false;
    EXPECT_THROW(Parser("a|").parse(hasCapture), ParseError);
    EXPECT_THROW(Parser("(a").parse(hasCapture), ParseError);
    EXPECT_THROW(Parser("a{2,1}").parse(hasCapture), ParseError);
}
