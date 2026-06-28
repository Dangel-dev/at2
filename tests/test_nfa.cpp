#include <gtest/gtest.h>
#include "regexDFA/Graphviz.h"
#include "regexDFA/NFA.h"
#include "regexDFA/Parser.h"
#include "regexDFA/Regex.h"

using namespace regexDFA;

TEST(NFATest, BuildAndDump) {
    bool hasCapture = false;
    Parser p("a(b|c)+d?");
    auto ast = p.parse(hasCapture);

    NFA nfa(ast);
    Graphviz::exportToFile("nfa_a_b_or_c_plus_d_opt.dot", nfa.dumpDot());

    EXPECT_GE(nfa.getStartState(), 0);
    EXPECT_GT(nfa.getStates().size(), 0);
}

TEST(NFATest, CaptureGroups) {
    bool hasCapture = false;
    Parser p("a(<group1>b|c)+d?");
    auto ast = p.parse(hasCapture);
    EXPECT_TRUE(hasCapture);

    NFA nfa(ast);
    Graphviz::exportToFile("nfa_capture.dot", nfa.dumpDot());
}
