#ifndef REGEXDFA_PARSER_H
#define REGEXDFA_PARSER_H

#include <stdexcept>
#include <string>
#include "regexDFA/AST.h"

namespace regexDFA {
    class Parser {
    public:
        explicit Parser(const std::string& pattern);

        // Возвращает корень AST и записывает во флаг hasCaptureGroups, есть ли именованные группы
        ASTNodePtr parse(bool& hasCaptureGroups);

    private:
        std::string _pattern;
        size_t _pos = 0;

        char peek() const;

        char get();

        bool match(char c);

        ASTNodePtr parseExpr(bool& hasCaptureGroups);

        ASTNodePtr parseConcat(bool& hasCaptureGroups);

        ASTNodePtr parseQuantifier(bool& hasCaptureGroups);

        ASTNodePtr parsePrimary(bool& hasCaptureGroups);

        ASTNodePtr unfoldRepetition(ASTNodePtr child, int minRep, int maxRep);
    };

    class ParseError : public std::runtime_error {
    public:
        explicit ParseError(const std::string& msg) : std::runtime_error(msg) {
        }
    };
}

#endif // REGEXDFA_PARSER_H
