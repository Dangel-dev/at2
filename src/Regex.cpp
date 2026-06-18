#include "regexDFA/Regex.h"
#include "regexDFA/Parser.h"
#include <vector>
#include <map>

namespace regexDFA {

Regex::Regex(const std::string& pattern) {
    compile(pattern);
}

Regex::Regex(DFA dfa) : _dfa(std::move(dfa)), _compiled(true) {}

void Regex::compile(const std::string& pattern) {
    _pattern = pattern;
    _hasCaptureGroups = false;
    
    Parser parser(pattern);
    auto ast = parser.parse(_hasCaptureGroups);
    
    // Всегда строим ДКА и минимизируем
    _dfa = DFA(ast);
    _dfa.minimize();
    
    // Если есть группы захвата, дополнительно строим НКА
    if (_hasCaptureGroups) {
        // Перепарсим, т.к. assignPositions мутирует дерево
        bool dummy = false;
        Parser parser2(pattern);
        auto ast2 = parser2.parse(dummy);
        _nfa = std::make_shared<NFA>(ast2);
    }
    
    _compiled = true;
}

bool Regex::fullMatch(const std::string& text) const {
    if (!_compiled) return false;
    int state = _dfa.getStartState();
    if (state == -1) return false;
    
    for (char c : text) {
        state = _dfa.nextState(state, c);
        if (state == -1) return false;
    }
    return _dfa.isAccepting(state);
}

bool Regex::search(const std::string& text) const {
    if (!_compiled) return false;
    int startState = _dfa.getStartState();
    if (startState == -1) return false;
    
    // Пробуем от каждой позиции найти совпадение через ДКА
    for (size_t startPos = 0; startPos <= text.size(); ++startPos) {
        int state = startState;
        // Проверяем пустое совпадение
        if (_dfa.isAccepting(state)) return true;
        
        for (size_t i = startPos; i < text.size(); ++i) {
            state = _dfa.nextState(state, text[i]);
            if (state == -1) break;
            if (_dfa.isAccepting(state)) return true;
        }
    }
    return false;
}

// ==================== Pike VM ====================

struct PikeThread {
    int stateId;
    std::map<std::string, std::pair<int, int>> captures;
};

bool Regex::search(const std::string& text, Match& match) const {
    if (!_compiled) { match.isMatch = false; return false; }
    
    // Если нет групп захвата, используем быстрый ДКА для поиска,
    // а потом просто определяем startPos и length
    if (!_hasCaptureGroups) {
        int startState = _dfa.getStartState();
        if (startState == -1) { match.isMatch = false; return false; }
        
        for (size_t startPos = 0; startPos <= text.size(); ++startPos) {
            int state = startState;
            if (_dfa.isAccepting(state)) {
                match.isMatch = true;
                match.startPos = static_cast<int>(startPos);
                match.length = 0;
                return true;
            }
            int lastAcceptLen = -1;
            for (size_t i = startPos; i < text.size(); ++i) {
                state = _dfa.nextState(state, text[i]);
                if (state == -1) break;
                if (_dfa.isAccepting(state)) {
                    lastAcceptLen = static_cast<int>(i - startPos + 1);
                }
            }
            if (lastAcceptLen >= 0) {
                match.isMatch = true;
                match.startPos = static_cast<int>(startPos);
                match.length = lastAcceptLen;
                return true;
            }
        }
        match.isMatch = false;
        return false;
    }
    
    // С группами захвата — Pike VM на НКА
    for (size_t startPos = 0; startPos <= text.size(); ++startPos) {
        if (pikeVMSearch(text, static_cast<int>(startPos), match)) {
            return true;
        }
    }
    match.isMatch = false;
    return false;
}

bool Regex::pikeVMSearch(const std::string& text, int startPos, Match& match) const {
    if (!_nfa) return false;
    
    const auto& states = _nfa->getStates();
    
    // Рекурсивная добавка epsilon-замыкания (с обработкой capture actions)
    // Используем итеративный стек чтобы не переполнить рекурсию
    auto addState = [&](std::vector<PikeThread>& list, 
                        PikeThread thread,
                        std::vector<bool>& inList,
                        int textPos) {
        std::vector<PikeThread> stack;
        stack.push_back(std::move(thread));
        
        while (!stack.empty()) {
            PikeThread t = std::move(stack.back());
            stack.pop_back();
            
            if (t.stateId < 0 || t.stateId >= (int)states.size()) continue;
            if (inList[t.stateId]) continue;
            
            const auto& s = states[t.stateId];
            
            // Обработка capture actions на epsilon-переходах
            if (s.capture.type == CaptureActionType::START_CAPTURE) {
                t.captures[s.capture.name].first = textPos;
            } else if (s.capture.type == CaptureActionType::END_CAPTURE) {
                t.captures[s.capture.name].second = textPos;
            }
            
            if (s.type == NFATransitionType::SPLIT) {
                // Split: добавляем оба потомка
                PikeThread t2 = t; // копия для второй ветки
                t2.stateId = s.out2;
                t.stateId = s.out1;
                stack.push_back(std::move(t2));
                stack.push_back(std::move(t));
            } else if (s.type == NFATransitionType::EPSILON) {
                // Epsilon: переходим по out1
                t.stateId = s.out1;
                stack.push_back(std::move(t));
            } else {
                // CHAR, DOT, MATCH — реальное состояние, добавляем в список
                inList[t.stateId] = true;
                list.push_back(std::move(t));
            }
        }
    };
    
    int numStates = states.size();
    std::vector<PikeThread> current, next;
    
    // Начальный поток
    {
        std::vector<bool> inList(numStates, false);
        PikeThread startThread;
        startThread.stateId = _nfa->getStartState();
        addState(current, std::move(startThread), inList, startPos);
    }
    
    // Сохраняем лучший найденный результат (жадный: самое длинное совпадение)
    bool found = false;
    Match bestMatch;
    
    for (int pos = startPos; pos <= (int)text.size(); ++pos) {
        // Проверяем, есть ли MATCH-состояние среди текущих потоков
        for (auto& t : current) {
            const auto& s = states[t.stateId];
            if (s.type == NFATransitionType::MATCH) {
                if (!found) {
                    found = true;
                    bestMatch.isMatch = true;
                    bestMatch.startPos = startPos;
                    bestMatch.length = pos - startPos;
                    bestMatch.groups = t.captures;
                } else if (pos - startPos > bestMatch.length) {
                    bestMatch.length = pos - startPos;
                    bestMatch.groups = t.captures;
                }
            }
        }
        
        if (pos >= (int)text.size()) break;
        char ch = text[pos];
        
        next.clear();
        std::vector<bool> inList(numStates, false);
        
        for (auto& t : current) {
            const auto& s = states[t.stateId];
            bool matches = false;
            if (s.type == NFATransitionType::CHAR && s.c == ch) matches = true;
            if (s.type == NFATransitionType::DOT) matches = true;
            
            if (matches) {
                PikeThread nt = t;
                nt.stateId = s.out1;
                addState(next, std::move(nt), inList, pos + 1);
            }
        }
        
        current = std::move(next);
        if (current.empty() && found) break;
        if (current.empty()) break;
    }
    
    if (found) {
        match = bestMatch;
        return true;
    }
    return false;
}

// ==================== Операции ====================

Regex Regex::invert(const Regex& r) {
    if (!r._compiled) return Regex();
    DFA dfaCopy = r._dfa;
    dfaCopy.invert();
    dfaCopy.minimize();
    return Regex(std::move(dfaCopy));
}

Regex Regex::invert(const std::string& p) {
    Regex r(p);
    return invert(r);
}

Regex Regex::intersect(const Regex& r1, const Regex& r2) {
    if (!r1._compiled || !r2._compiled) return Regex();
    DFA result = r1._dfa.intersectWith(r2._dfa);
    result.minimize();
    return Regex(std::move(result));
}

Regex Regex::intersect(const std::string& p1, const std::string& p2) {
    Regex r1(p1);
    Regex r2(p2);
    return intersect(r1, r2);
}

} // namespace regexDFA
