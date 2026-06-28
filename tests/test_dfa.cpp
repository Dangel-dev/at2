#include <gtest/gtest.h>
#include "regexDFA/DFA.h"
#include "regexDFA/Graphviz.h"
#include "regexDFA/Parser.h"

using namespace regexDFA;

TEST(DFATest, BasicConstruction) {
    bool hasCapture = false;
    Parser p("(a|b)+a");
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    
    // Проверка стартового состояния
    int start = dfa.getStartState();
    EXPECT_GE(start, 0);
    
    // Проверка переходов (a|b)+a
    int q1 = dfa.nextState(start, 'a');
    int q2 = dfa.nextState(start, 'b');
    
    EXPECT_GE(q1, 0);
    EXPECT_GE(q2, 0);
    
    // 'b' не ведет к допускающему состоянию
    EXPECT_FALSE(dfa.isAccepting(q2));
    
    // 'a' может вести к допускающему состоянию (так как a|b+a)
    // Но так как "a" матчится с (a|b)+ и a, DFA перейдет в состояние, которое одновременно и конец, и цикл.
    // Реально: "a" еще не закончено, так как плюс требует 1 a/b, а в конце еще одно a.
    // Так что для "aa" мы должны попасть в принимающее:
    int q3 = dfa.nextState(q1, 'a');
    EXPECT_TRUE(dfa.isAccepting(q3));
    
    // Дамп DFA в файл
    std::string dot = dfa.dumpDot();
    Graphviz::exportToFile("dfa_a_or_b_plus_a.dot", dot);
}

TEST(DFATest, DotConstruction) {
    bool hasCapture = false;
    Parser p("a.b");
    auto ast = p.parse(hasCapture);
    
    DFA dfa(ast);
    
    int start = dfa.getStartState();
    int q1 = dfa.nextState(start, 'a');
    int q2 = dfa.nextState(q1, 'X'); // Точка совпадает с 'X'
    int q3 = dfa.nextState(q2, 'b');
    
    EXPECT_TRUE(dfa.isAccepting(q3));
}
