#ifndef REGEXDFA_DFA_H
#define REGEXDFA_DFA_H

#include <vector>
#include <map>
#include <set>
#include <string>
#include <memory>
#include "regexDFA/AST.h"

namespace regexDFA {

class DFA {
public:
    DFA() = default;
    explicit DFA(ASTNodePtr root);

    // Возвращает стартовое состояние. -1 — состояние ошибки
    int getStartState() const { return _startState; }
    
    // Возвращает следующее состояние по символу, либо -1, если переход в состояние ошибки
    int nextState(int state, char c) const;
    
    // Проверка, является ли состояние допускающим
    bool isAccepting(int state) const;

    // Минимизация ДКА по алгоритму Хопкрофта
    void minimize();
    
    // Удаление "мертвых" состояний (из которых недостижимо принимающее состояние)
    void removeDeadStates();

    // Операции над графами (Этап 5)
    void invert();
    DFA intersectWith(const DFA& other) const;
    bool isEquivalent(const DFA& other) const;

    // Дамп ДКА в формат Graphviz DOT
    std::string dumpDot() const;

    // Доступ к внутренним структурам для метода K-пути
    size_t getStateCount() const { return _transitions.size(); }
    const std::vector<std::map<char, int>>& getTransitions() const { return _transitions; }
    const std::vector<bool>& getAcceptingStates() const { return _accepting; }

private:
    int _startState = -1;
    
    // Таблица переходов: индекс вектора - это ID состояния, внутри map: символ -> ID следующего состояния.
    // -1 означает переход в sink state (состояние ошибки).
    std::vector<std::map<char, int>> _transitions;
    
    // Принимающие состояния
    std::vector<bool> _accepting;
    
    // Массив множеств позиций (not used)
    std::vector<std::set<int>> _states;
};

} // namespace regexDFA

#endif // REGEXDFA_DFA_H
