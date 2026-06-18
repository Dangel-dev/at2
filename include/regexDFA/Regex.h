#ifndef REGEXDFA_REGEX_H
#define REGEXDFA_REGEX_H
#include <string>
#include <memory>
#include "Match.h"
#include "DFA.h"
#include "NFA.h"
namespace regexDFA {
class Regex {
public:
    Regex() = default;
    explicit Regex(const std::string& pattern);
    
    void compile(const std::string& pattern);
    
    // Поиск первого вхождения в тексте (быстрый ДКА-движок)
    bool search(const std::string& text) const;
    
    // Поиск первого вхождения + извлечение групп захвата (Pike VM на НКА)
    bool search(const std::string& text, Match& match) const;
    
    // Полное совпадение всей строки (ДКА)
    bool fullMatch(const std::string& text) const;
    // Математические операции над языками (ДКА)
    static Regex invert(const Regex& r);
    static Regex invert(const std::string& p);
    
    static Regex intersect(const Regex& r1, const Regex& r2);
    static Regex intersect(const std::string& p1, const std::string& p2);
    // Доступ к внутренним структурам для визуализации и тестов
    const DFA& getDFA() const { return _dfa; }
    bool hasCaptureGroups() const { return _hasCaptureGroups; }
private:
    std::string _pattern;
    // Указатели/члены для AST, DFA, NFA будут добавлены на следующих этапах
    DFA _dfa;
    std::shared_ptr<NFA> _nfa;
    bool _hasCaptureGroups = false;
    bool _compiled = false;
    
    // Pike VM: симуляция НКА с извлечением групп захвата
    bool pikeVMSearch(const std::string& text, int startPos, Match& match) const;
    // Построение Regex напрямую из готового ДКА (для invert/intersect)
    Regex(DFA dfa);
};
} // namespace regexDFA
#endif // REGEXDFA_REGEX_H
