#include <iostream>
#include <string>
#include <sstream>
#include "regexDFA/Regex.h"
#include "regexDFA/Parser.h"
#include "regexDFA/DFA.h"
#include "regexDFA/NFA.h"
#include "regexDFA/Graphviz.h"

using namespace regexDFA;

// ---- Helpers ---------------------------------------------------------------

static void printSeparator(char c = '-', int width = 60) {
    std::cout << std::string(width, c) << "\n";
}

static void printHeader(const std::string& title) {
    printSeparator('=');
    std::cout << "  " << title << "\n";
    printSeparator('=');
}

static void printBool(const std::string& label, bool value) {
    std::cout << "  " << label << ": "
              << (value ? "\033[32mYES\033[0m" : "\033[31mNO\033[0m") << "\n";
}

// ---- Commands --------------------------------------------------------------

// match <pattern> <text>
static void cmdMatch(const std::string& pattern, const std::string& text) {
    printHeader("fullMatch");
    try {
        Regex re(pattern);
        bool ok = re.fullMatch(text);
        std::cout << "  Pattern : " << pattern << "\n";
        std::cout << "  Text    : " << text << "\n";
        printBool("fullMatch", ok);
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// search <pattern> <text>
static void cmdSearch(const std::string& pattern, const std::string& text) {
    printHeader("search (substring)");
    try {
        Regex re(pattern);
        Match m;
        bool ok = re.search(text, m);
        std::cout << "  Pattern : " << pattern << "\n";
        std::cout << "  Text    : " << text << "\n";
        printBool("found", ok);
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
// Generates DFA .dot + .png and NFA .dot + .png
static void cmdVis(const std::string& pattern, const std::string& basename) {
    printHeader("visualize");
    try {
        bool hasCapture = false;
        Parser p(pattern);
        auto ast = p.parse(hasCapture);
        std::cout << "  Pattern  : " << pattern << "\n";

        // ---- AST ----
        std::string astFile = basename + "_ast.dot";
        Graphviz::exportAST(astFile, ast);
        std::cout << "  AST      : " << astFile << ".png\n";

        // ---- Raw DFA ----
        DFA rawDfa(ast);
        std::string rawDfaFile = basename + "_dfa_raw.dot";
        Graphviz::exportToFile(rawDfaFile, rawDfa.dumpDot());
        std::cout << "  DFA raw  : " << rawDfaFile << ".png\n";

        // ---- Minimized DFA ----
        DFA minDfa(ast);
        minDfa.minimize();
        std::string minDfaFile = basename + "_dfa_min.dot";
        Graphviz::exportToFile(minDfaFile, minDfa.dumpDot());
        std::cout << "  DFA min  : " << minDfaFile << ".png\n";

        // ---- NFA (если есть группы захвата) ----
        if (hasCapture) {
            bool dummy = false;
            Parser p2(pattern);
            auto ast2 = p2.parse(dummy);
            NFA nfa(ast2);
            std::string nfaFile = basename + "_nfa.dot";
            Graphviz::exportToFile(nfaFile, nfa.dumpDot());
            std::cout << "  NFA      : " << nfaFile << ".png\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// invert <pattern>  — показываем, что инвертированный автомат принимает
static void cmdInvert(const std::string& pattern, const std::string& testText) {
    printHeader("invert");
    try {
        Regex inv = Regex::invert(pattern);
        std::cout << "  Pattern (original): " << pattern << "\n";
        std::cout << "  Test text         : " << testText << "\n";
        printBool("original.fullMatch", Regex(pattern).fullMatch(testText));
        printBool("inverted.fullMatch", inv.fullMatch(testText));

        // Визуализируем инвертированный ДКА
        std::string fname = "inverted_" + pattern.substr(0, 8) + ".dot";
        Graphviz::exportToFile(fname, inv.getDFA().dumpDot());
        std::cout << "  Inverted DFA: " << fname << ".png\n";
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// intersect <pattern1> <pattern2> <testText>
static void cmdIntersect(const std::string& p1, const std::string& p2, const std::string& testText) {
    printHeader("intersect");
    try {
        Regex inter = Regex::intersect(p1, p2);
        std::cout << "  Pattern 1: " << p1 << "\n";
        std::cout << "  Pattern 2: " << p2 << "\n";
        std::cout << "  Test text: " << testText << "\n";
        printBool("p1.fullMatch", Regex(p1).fullMatch(testText));
        printBool("p2.fullMatch", Regex(p2).fullMatch(testText));
        printBool("intersect.fullMatch", inter.fullMatch(testText));

        std::string fname = "intersect.dot";
        Graphviz::exportToFile(fname, inter.getDFA().dumpDot());
        std::cout << "  Intersect DFA: " << fname << ".png\n";
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << "\n";
    }
}

// ---- Help ------------------------------------------------------------------

static void printHelp() {
    printSeparator('=');
    std::cout << "  regexDFA interactive shell\n";
    printSeparator('=');
    std::cout << R"(
  Commands:
    match <pattern> <text>
        Full-match text against pattern (DFA).

    search <pattern> <text>
        Find first occurrence; extract capture groups if any.

    vis <pattern> [basename]
        Generate AST / DFA / NFA images (requires Graphviz on PATH).
        Default basename = "out".

    invert <pattern> <testText>
        Invert the DFA language; compare original vs inverted on testText.

    intersect <p1> <p2> <testText>
        Intersect two DFA languages; test all three against testText.

    help
        Show this message.

    quit / exit
        Exit the shell.

  Escaping:
    Use & to escape special chars:  &( &) &| &+ &? &{ &} &&
    Dot (.) matches any character.
    Named capture groups: (<name>pattern)

  Example session:
    > vis a+b out
    > match a+b aab
    > search (<word>a+)b xxxaaabyyy
    > invert ab abc
    > intersect a+ (a|b)+ ab
)" << "\n";
}

// ---- REPL ------------------------------------------------------------------

int main(int argc, char** argv) {




    std::cout << "\033[1;36m";
    std::cout << R"(
 ____                      ____  _____    _
|  _ \ ___  __ _  _____  _|  _ \|  ___|  / \
| |_) / _ \/ _` |/ _ \ \/ / | | | |_    / _ \
|  _ <  __/ (_| |  __/>  <| |_| |  _|  / ___ \
|_| \_\___|\__, |\___/_/\_\____/|_|    /_/   \_\
           |___/
    Interactive regex DFA shell
)";
    std::cout << "\033[0m";
    std::cout << "Type 'help' for commands.\n\n";

    // If args provided, run single command then exit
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

    // Interactive REPL
    std::string line;
    while (true) {
        std::cout << "\033[1;33mregex>\033[0m ";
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
            if (tokens.size() < 3) { std::cerr << "Usage: match <pattern> <text>\n"; continue; }
            cmdMatch(tokens[1], tokens[2]);
        } else if (cmd == "search") {
            if (tokens.size() < 3) { std::cerr << "Usage: search <pattern> <text>\n"; continue; }
            cmdSearch(tokens[1], tokens[2]);
        } else if (cmd == "vis") {
            if (tokens.size() < 2) { std::cerr << "Usage: vis <pattern> [basename]\n"; continue; }
            cmdVis(tokens[1], tokens.size() >= 3 ? tokens[2] : "out");
        } else if (cmd == "invert") {
            if (tokens.size() < 3) { std::cerr << "Usage: invert <pattern> <testText>\n"; continue; }
            cmdInvert(tokens[1], tokens[2]);
        } else if (cmd == "intersect") {
            if (tokens.size() < 4) { std::cerr << "Usage: intersect <p1> <p2> <testText>\n"; continue; }
            cmdIntersect(tokens[1], tokens[2], tokens[3]);
        } else {
            std::cerr << "Unknown command: '" << cmd << "'. Type 'help'.\n";
        }
    }

    return 0;
}
