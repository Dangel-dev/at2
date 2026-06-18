#include <algorithm>
#include <iostream>
#include <string>
#include <sstream>
#include "regexDFA/Regex.h"
#include "regexDFA/Parser.h"
#include "regexDFA/DFA.h"
#include "regexDFA/NFA.h"
#include "regexDFA/Graphviz.h"

using namespace regexDFA;

// match <pattern> <text>
static void cmdMatch(const std::string& pattern, const std::string& text) {
    try {
        Regex re(pattern);
        bool ok = re.fullMatch(text);
        std::cout << "\tPattern : " << pattern << "\n";
        std::cout << "\tText\t: " << text << "\n";
        std::cout << "\tRes\t: " << ok << "\n";
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// search <pattern> <text>
static void cmdSearch(const std::string& pattern, const std::string& text) {
    try {
        Regex re(pattern);
        Match m;
        bool ok = re.search(text, m);
        std::cout << "\tPattern : " << pattern << "\n";
        std::cout << "\tText\t: " << text << "\n";
        std::cout << "\tRes\t: " << ok << "\n";
        if (ok) {
            std::cout << "  startPos: " << m.startPos << "\n";
            std::cout << "  length  : " << m.length << "\n";
            std::cout << "  substr  : \""
                      << text.substr(m.startPos, m.length) << "\"\n";
            if (!m.groups.empty()) {
                std::cout << "  Groups:\n";
                for (auto& [name, range] : m.groups) {
                    std::string captured = text.substr(range.first, range.second - range.first);
                    std::cout << "    <" << name << "> ["
                              << range.first << "," << range.second << ")"
                              << " = \"" << captured << "\"\n";
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// vis <pattern> [basename]
// Generates DFA and NFA .dot + .png
static void cmdVis(const std::string& pattern, const std::string& basename) {
    try {
        bool hasCapture = false;
        Parser p(pattern);
        std::cout << "\tPattern : " << pattern << "\n";

        // AST
        auto ast = p.parse(hasCapture);
        std::string astFile = basename + "_ast.dot";
        Graphviz::exportAST(astFile, ast);
        std::cout << "\tAST\t\t: " << astFile << ".png\n";

        // Raw DFA
        DFA rawDfa(ast);
        std::string rawDfaFile = basename + "_dfa_raw.dot";
        Graphviz::exportToFile(rawDfaFile, rawDfa.dumpDot());
        std::cout << "\tDFA raw\t: " << rawDfaFile << ".png\n";

        // Min DFA
        DFA minDfa(ast);
        minDfa.minimize();
        std::string minDfaFile = basename + "_dfa_min.dot";
        Graphviz::exportToFile(minDfaFile, minDfa.dumpDot());
        std::cout << " \tDFA min\t: " << minDfaFile << ".png\n";

        // NFA
        if (hasCapture) {
            NFA nfa(ast);
            std::string nfaFile = basename + "_nfa.dot";
            Graphviz::exportToFile(nfaFile, nfa.dumpDot());
            std::cout << "\tNFA\t\t: " << nfaFile << ".png\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "\tError: " << e.what() << "\n";
    }
}

// invert <pattern>  — показываем, что инвертированный автомат принимает
static void cmdInvert(const std::string& pattern, const std::string& testText) {
    try {
        std::string invText = testText;
        std::reverse(invText.begin(), invText.end());

        Regex orig = Regex(pattern);
        Regex inv = Regex::invert(orig);

        std::cout << "\tPattern (original): " << pattern << "\n";

        std::cout << "\tTest text         : " << testText << "\n";
        std::cout << "\tMatch             : " << orig.fullMatch(testText) << "\n";

        std::cout << "\tInv text          : " << invText << "\n";
        std::cout << "\tInv Match         : " << inv.fullMatch(invText) << "\n";

        Graphviz::exportToFile("orig.dot", orig.getDFA().dumpDot());
        Graphviz::exportToFile("inv.dot", inv.getDFA().dumpDot());
    } catch (const std::exception& e) {
        std::cerr << "\tError: " << e.what() << "\n";
    }
}

// intersect <pattern1> <pattern2> <testText>
static void cmdIntersect(const std::string& p1, const std::string& p2, const std::string& testText) {
    try {
        Regex or1 (p1);
        Regex or2 (p2);
        Regex inter = Regex::intersect(p1, p2);
        std::cout << "\tPattern 1: " << p1 << "\n";
        std::cout << "\tPattern 2: " << p2 << "\n";
        std::cout << "\tTest text: " << testText << "\n";
        std::cout << "\tMatch 1  : " << or1.fullMatch(testText) << "\n";
        std::cout << "\tMatch 2  : " << or2.fullMatch(testText) << "\n";
        std::cout << "\tInter 2  : " << inter.fullMatch(testText) << "\n";

        std::string interName = "int_a" + p1.substr(0, 4) + "_" + p2.substr(0, 4) + ".dot";
        Graphviz::exportToFile(interName, inter.getDFA().dumpDot());
        std::cout << "\tIntersect DFA: " << interName << ".png\n";
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

static void printHelp() {
    std::cout << R"(  Commands:
    match <pattern> <text>
    search <pattern> <text>
    vis <pattern> [basename]
    invert <pattern> <testText>
    intersect <p1> <p2> <testText>
    help
    quit / exit)" << std::endl;
}


int main(int argc, char** argv) {
    std::cout << "Type 'help' for commands.\n\n";

    if (argc > 1) {
        std::string cmd(argv[1]);
        if (cmd == "match" && argc >= 4) {
            cmdMatch(argv[2], argv[3]);
        } else if (cmd == "search" && argc >= 4) {
            cmdSearch(argv[2], argv[3]);
        } else if (cmd == "vis" && argc >= 3) {
            cmdVis(argv[2], argc >= 4 ? argv[3] : "out");
        } else if (cmd == "invert" && argc >= 4) {
            cmdInvert(argv[2], argv[3]);
        } else if (cmd == "intersect" && argc >= 5) {
            cmdIntersect(argv[2], argv[3], argv[4]);
        } else {
            printHelp();
        }
        return 0;
    }

    std::string line;
    while (true) {
        if (!std::getline(std::cin, line)) break;

        // Tokenize
        std::istringstream iss(line);
        std::vector<std::string> tokens;
        std::string tok;
        while (iss >> tok) tokens.push_back(tok);
        if (tokens.empty()) continue;

        const std::string& cmd = tokens[0];

        if (cmd == "quit" || cmd == "exit") {
            std::cout << "Bye!\n";
            break;
        } else if (cmd == "help") {
            printHelp();
        } else if (cmd == "match") {
            if (tokens.size() < 3) continue;
            cmdMatch(tokens[1], tokens[2]);
        } else if (cmd == "search") {
            if (tokens.size() < 3) continue;
            cmdSearch(tokens[1], tokens[2]);
        } else if (cmd == "vis") {
            if (tokens.size() < 2) continue;
            cmdVis(tokens[1], tokens.size() >= 3 ? tokens[2] : "out");
        } else if (cmd == "invert") {
            if (tokens.size() < 3) continue;
            cmdInvert(tokens[1], tokens[2]);
        } else if (cmd == "intersect") {
            if (tokens.size() < 4) continue;
            cmdIntersect(tokens[1], tokens[2], tokens[3]);
        } else {
            std::cerr << "Unknown command: '" << cmd << "'. Type 'help'.\n";
        }
    }

    return 0;
}
