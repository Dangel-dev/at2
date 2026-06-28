#ifndef REGEXDFA_REGEX_H
#define REGEXDFA_REGEX_H

#include <memory>
#include <string>
#include "DFA.h"
#include "Match.h"
#include "NFA.h"

namespace regexDFA {
    class Regex {
    public:
        Regex() = default;

        explicit Regex(const std::string& pattern);

        void compile(const std::string& pattern);

        // Поиск первого вхождения в тексте
        bool search(const std::string& text) const;

        // Поиск первого вхождения + извлечение групп захвата
        bool search(const std::string& text, Match& match) const;

        // Полное совпадение всей строки
        bool fullMatch(const std::string& text) const;

        static Regex invert(const Regex& r);

        static Regex invert(const std::string& p);

        static Regex intersect(const Regex& r1, const Regex& r2);

        static Regex intersect(const std::string& p1, const std::string& p2);

        const DFA& getDFA() const { return _dfa; }
        bool hasCaptureGroups() const { return _hasCaptureGroups; }

    private:
        std::string _pattern;
        DFA _dfa;
        std::shared_ptr<NFA> _nfa;
        bool _hasCaptureGroups = false;
        bool _compiled = false;

        bool pikeVMSearch(const std::string& text, int startPos, Match& match) const;

        Regex(DFA dfa);
    };
}
#endif // REGEXDFA_REGEX_H
