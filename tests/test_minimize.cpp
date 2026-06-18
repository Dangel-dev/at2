#include <gtest/gtest.h>
#include "regexDFA/Parser.h"
#include "regexDFA/DFA.h"
#include "regexDFA/Graphviz.h"

using namespace regexDFA;

TEST(DFATest, MinimizeAOrA) {
    bool hasCapture = false;
    Parser p("a|a");
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    Graphviz::exportToFile("dfa_a_or_a_unminimized.dot", dfa.dumpDot());
    
    dfa.minimize();
    Graphviz::exportToFile("dfa_a_or_a_minimized.dot", dfa.dumpDot());
    
    // a|a is just 'a'. Minimized DFA should have exactly 2 states: start and accepting.
    int start = dfa.getStartState();
    EXPECT_GE(start, 0);
    int q1 = dfa.nextState(start, 'a');
    EXPECT_GE(q1, 0);
    EXPECT_TRUE(dfa.isAccepting(q1));
    
    // Since sink states are removed/omitted, nextState(start, 'b') should be -1
    EXPECT_EQ(dfa.nextState(start, 'b'), -1);
}

TEST(DFATest, MinimizeRepetitions) {
    bool hasCapture = false;
    Parser p("a{2,3}");
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    Graphviz::exportToFile("dfa_a_2_3_unminimized.dot", dfa.dumpDot());
    dfa.minimize();
    Graphviz::exportToFile("dfa_a_2_3_minimized.dot", dfa.dumpDot());
}
