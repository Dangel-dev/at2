#include "regexDFA/Parser.h"
#include <cctype>

namespace regexDFA {
    Parser::Parser(const std::string& pattern) : _pattern(pattern), _pos(0) {
    }

    char Parser::peek() const {
        if (_pos >= _pattern.length()) return '\0';
        return _pattern[_pos];
    }

    char Parser::get() {
        if (_pos >= _pattern.length()) return '\0';
        return _pattern[_pos++];
    }

    bool Parser::match(char c) {
        if (peek() == c) {
            get();
            return true;
        }
        return false;
    }

    ASTNodePtr Parser::parse(bool& hasCaptureGroups) {
        if (_pattern.empty()) {
            throw ParseError("Empty pattern not allowed");
        }
        ASTNodePtr root = parseExpr(hasCaptureGroups);
        if (_pos < _pattern.length()) {
            throw ParseError("Unexpected character at end of pattern");
        }
        if (!root) {
            throw ParseError("Failed to parse pattern");
        }

        // ConcatNode с EndNode
        root = std::make_shared<ConcatNode>(root, std::make_shared<EndNode>());

        return root;
    }

    ASTNodePtr Parser::parseExpr(bool& hasCaptureGroups) {
        ASTNodePtr left = parseConcat(hasCaptureGroups);
        if (!left) return nullptr;

        while (peek() == '|') {
            get();
            ASTNodePtr right = parseConcat(hasCaptureGroups);
            if (!right) throw ParseError("Expected expression after '|'");
            left = std::make_shared<OrNode>(left, right);
        }
        return left;
    }

    ASTNodePtr Parser::parseConcat(bool& hasCaptureGroups) {
        ASTNodePtr left = parseQuantifier(hasCaptureGroups);
        if (!left) return nullptr;

        while (_pos < _pattern.length()) {
            char c = peek();
            if (c == '|' || c == ')') break;

            ASTNodePtr right = parseQuantifier(hasCaptureGroups);
            if (!right) break;
            left = std::make_shared<ConcatNode>(left, right);
        }
        return left;
    }

    ASTNodePtr Parser::parseQuantifier(bool& hasCaptureGroups) {
        ASTNodePtr node = parsePrimary(hasCaptureGroups);
        if (!node) return nullptr;

        while (_pos < _pattern.length()) {
            char c = peek();
            if (c == '+') {
                get();
                node = std::make_shared<PlusNode>(node);
            } else if (c == '?') {
                get();
                node = std::make_shared<OptionNode>(node);
            } else if (c == '{') {
                size_t savedPos = _pos;
                get();

                std::string minStr;
                while (isdigit(peek())) minStr += get();

                int minRep = minStr.empty() ? 0 : std::stoi(minStr);
                int maxRep = -1;

                if (peek() == ',') {
                    get();
                    std::string maxStr;
                    while (isdigit(peek())) maxStr += get();
                    if (!maxStr.empty()) maxRep = std::stoi(maxStr);
                } else {
                    maxRep = minRep;
                }

                if (peek() != '}') {
                    _pos = savedPos;
                    break;
                }
                get();
                node = unfoldRepetition(node, minRep, maxRep);
            } else {
                break;
            }
        }
        return node;
    }

    ASTNodePtr Parser::parsePrimary(bool& hasCaptureGroups) {
        if (_pos >= _pattern.length()) return nullptr;

        char c = peek();
        if (c == '(') {
            get();
            bool isCapture = false;
            std::string captureName;

            if (peek() == '<') {
                size_t savedPos = _pos;
                get();
                std::string name;
                while (_pos < _pattern.length() && peek() != '>' && peek() != ')') {
                    name += get();
                }
                if (peek() == '>') {
                    get();
                    isCapture = true;
                    captureName = name;
                    hasCaptureGroups = true;
                } else {
                    _pos = savedPos;
                }
            }

            ASTNodePtr inner = parseExpr(hasCaptureGroups);
            if (!inner) throw ParseError("Empty parentheses not allowed");

            if (!match(')')) {
                throw ParseError("Missing closing parenthesis");
            }

            if (isCapture) {
                return std::make_shared<CaptureNode>(inner, captureName);
            }
            return inner;
        } else if (c == '&') {
            get();
            if (_pos >= _pattern.length()) throw ParseError("Incomplete escape sequence");
            return std::make_shared<CharNode>(get());
        } else if (c == '.') {
            get();
            return std::make_shared<CharNode>('.', true);
        } else if (c == '|' || c == ')' || c == '+' || c == '?' || c == '{') {
            return nullptr;
        } else {
            return std::make_shared<CharNode>(get());
        }
    }

    ASTNodePtr Parser::unfoldRepetition(ASTNodePtr child, int minRep, int maxRep) {
        if (minRep == 0 && maxRep == 0) {
            throw ParseError("{0,0}");
        }
        if (maxRep != -1 && minRep > maxRep) {
            throw ParseError("Invalid repetition range");
        }

        ASTNodePtr res = nullptr;
        for (int i = 0; i < minRep; ++i) {
            ASTNodePtr cloned = child->clone();
            if (!res) res = cloned;
            else res = std::make_shared<ConcatNode>(res, cloned);
        }

        if (maxRep == -1) {
            // e.g. a{2,} -> aa(a+)?
            ASTNodePtr plusNode = std::make_shared<PlusNode>(child->clone());
            ASTNodePtr optNode = std::make_shared<OptionNode>(plusNode);
            if (!res) res = optNode;
            else res = std::make_shared<ConcatNode>(res, optNode);
        } else {
            for (int i = minRep; i < maxRep; ++i) {
                ASTNodePtr optNode = std::make_shared<OptionNode>(child->clone());
                if (!res) res = optNode;
                else res = std::make_shared<ConcatNode>(res, optNode);
            }
        }
        return res;
    }
}
