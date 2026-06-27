#ifndef REGEXDFA_KPATH_H
#define REGEXDFA_KPATH_H

#include "regexDFA/DFA.h"
#include <string>
#include <vector>

namespace regexDFA {

    class KPath {
    public:
        static std::string restoreRegex(const DFA& dfa);

    private:
        enum class RType { EMPTY_SET, EPSILON, CHAR, CONCAT, UNION, STAR, PAREN, OPTION };

        struct RString {
            RType type;
            std::string s;

            static RString EmptySet() { return {RType::EMPTY_SET, ""}; }
            static RString Epsilon() { return {RType::EPSILON, ""}; }
            static RString Char(char c);
            
            std::string toStr() const;
            bool isEpsilon() const { return type == RType::EPSILON; }
            bool isEmptySet() const { return type == RType::EMPTY_SET; }
        };

        static RString makeUnion(const RString& a, const RString& b);
        static RString makeConcat(const RString& a, const RString& b);
        static RString makeStar(const RString& a);
        static RString makeOption(const RString& a);
    };

}

#endif // REGEXDFA_KPATH_H
