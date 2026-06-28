#include "regexDFA/DFA.h"
#include <algorithm>
#include <iostream>
#include <list>
#include <queue>

namespace regexDFA {
    DFA::DFA(const ASTNodePtr& root) {
        if (!root) return;

        std::map<int, LeafInfo> leafMap;
        int currentPos = 0;
        root->assignPositions(currentPos, leafMap);

        std::map<int, std::set<int> > followposMap;
        root->computeFollowpos(followposMap);

        std::map<std::set<int>, int> dstates;
        std::queue<std::set<int> > unmarkedQueue;

        std::set<int> startSet = root->firstpos();
        dstates[startSet] = 0;
        unmarkedQueue.push(startSet);

        _states.push_back(startSet);
        _transitions.emplace_back();
        _accepting.push_back(false);
        _startState = 0;

        while (!unmarkedQueue.empty()) {
            std::set<int> currentSet = unmarkedQueue.front();
            unmarkedQueue.pop();
            int currentStateId = dstates[currentSet];

            for (int pos: currentSet) {
                if (leafMap[pos].isEnd) {
                    _accepting[currentStateId] = true;
                    break;
                }
            }

            for (int c = 32; c <= 126; ++c) {
                char ch = static_cast<char>(c);
                std::set<int> nextSet;

                for (int pos: currentSet) {
                    auto& leaf = leafMap[pos];
                    if (!leaf.isEnd) {
                        if (leaf.isDot || leaf.c == ch) {
                            const auto& fp = followposMap[pos];
                            nextSet.insert(fp.begin(), fp.end());
                        }
                    }
                }

                if (nextSet.empty()) {
                    _transitions[currentStateId][ch] = -1; // sink state
                } else {
                    if (dstates.find(nextSet) == dstates.end()) {
                        int newId = _states.size();
                        dstates[nextSet] = newId;
                        _states.push_back(nextSet);
                        _transitions.emplace_back();
                        _accepting.push_back(false);
                        unmarkedQueue.push(nextSet);
                    }
                    _transitions[currentStateId][ch] = dstates[nextSet];
                }
            }
        }
    }

    int DFA::nextState(int state, char c) const {
        if (state < 0 || state >= _transitions.size()) return -1;
        auto it = _transitions[state].find(c);
        if (it != _transitions[state].end()) {
            return it->second;
        }
        return -1;
    }

    bool DFA::isAccepting(int state) const {
        if (state < 0 || state >= _accepting.size()) return false;
        return _accepting[state];
    }

    void DFA::removeDeadStates() {
        int N = _transitions.size();
        if (N == 0) return;

        std::vector<bool> canReach(N, false);
        std::vector<std::vector<int> > reverseAdj(N);

        std::queue<int> q;
        for (int i = 0; i < N; ++i) {
            if (_accepting[i]) {
                canReach[i] = true;
                q.push(i);
            }
            for (auto& kv: _transitions[i]) {
                if (kv.second != -1) {
                    reverseAdj[kv.second].push_back(i);
                }
            }
        }

        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v: reverseAdj[u]) {
                if (!canReach[v]) {
                    canReach[v] = true;
                    q.push(v);
                }
            }
        }

        for (int i = 0; i < N; ++i) {
            for (auto& kv: _transitions[i]) {
                if (kv.second != -1 && !canReach[kv.second]) {
                    kv.second = -1;
                }
            }
        }

        if (_startState != -1 && !canReach[_startState]) {
            _transitions.clear();
            _accepting.clear();
            _startState = -1;
        }
    }


    void DFA::minimize() {
        removeDeadStates();
        if (_transitions.empty() || _startState == -1) return;

        int N = _transitions.size();
        bool needsSink = false;
        for (int i = 0; i < N; ++i) {
            for (int c = 32; c <= 126; ++c) {
                if (nextState(i, static_cast<char>(c)) == -1) {
                    needsSink = true;
                    break;
                }
            }
        }

        int sink = -1;
        if (needsSink) {
            sink = N;
            _transitions.emplace_back();
            _accepting.push_back(false);
            for (int c = 32; c <= 126; ++c) {
                _transitions[sink][static_cast<char>(c)] = sink;
            }
            for (int i = 0; i < N; ++i) {
                for (int c = 32; c <= 126; ++c) {
                    char ch = static_cast<char>(c);
                    if (nextState(i, ch) == -1) {
                        _transitions[i][ch] = sink;
                    }
                }
            }
            N++;
        }

        std::set<int> F, nonF;
        for (int i = 0; i < N; ++i) {
            if (_accepting[i]) F.insert(i);
            else nonF.insert(i);
        }

        std::vector<std::set<int> > P;
        std::list<std::set<int> > W;

        if (!F.empty()) {
            P.push_back(F);
            W.push_back(F);
        }
        if (!nonF.empty()) {
            P.push_back(nonF);
            W.push_back(nonF);
        }

        while (!W.empty()) {
            std::set<int> A = W.front();
            W.pop_front();

            for (int c = 32; c <= 126; ++c) {
                char ch = static_cast<char>(c);
                std::set<int> X;
                for (int i = 0; i < N; ++i) {
                    if (A.count(_transitions[i][ch])) {
                        X.insert(i);
                    }
                }
                if (X.empty()) continue;

                std::vector<std::set<int> > newP;
                for (auto& Y: P) {
                    std::set<int> Y1, Y2;
                    for (int y: Y) {
                        if (X.count(y)) Y1.insert(y);
                        else Y2.insert(y);
                    }

                    if (!Y1.empty() && !Y2.empty()) {
                        newP.push_back(Y1);
                        newP.push_back(Y2);

                        auto it = std::find(W.begin(), W.end(), Y);
                        if (it != W.end()) {
                            W.erase(it);
                            W.push_back(Y1);
                            W.push_back(Y2);
                        } else {
                            if (Y1.size() <= Y2.size()) W.push_back(Y1);
                            else W.push_back(Y2);
                        }
                    } else {
                        newP.push_back(Y);
                    }
                }
                P = newP;
            }
        }

        std::vector<std::map<char, int> > newTransitions(P.size());
        std::vector<bool> newAccepting(P.size(), false);
        int newStartState = 0;

        std::vector<int> classMap(N);
        int newSinkClass = -1;
        for (size_t i = 0; i < P.size(); ++i) {
            for (int state: P[i]) {
                classMap[state] = i;
                if (state == _startState) newStartState = i;
                if (state == sink) newSinkClass = i;
                if (_accepting[state]) newAccepting[i] = true;
            }
        }

        std::vector<int> finalMap(P.size(), -1);
        int finalCount = 0;
        for (size_t i = 0; i < P.size(); ++i) {
            if (i == newSinkClass) continue;
            finalMap[i] = finalCount++;
        }

        std::vector<std::map<char, int> > finalTrans(finalCount);
        std::vector<bool> finalAcc(finalCount);
        int finalStart = finalMap[newStartState];

        for (size_t i = 0; i < P.size(); ++i) {
            if (i == newSinkClass) continue;
            int fid = finalMap[i];
            finalAcc[fid] = newAccepting[i];
            int rep = *P[i].begin();

            for (int c = 32; c <= 126; ++c) {
                char ch = static_cast<char>(c);
                int targetOld = _transitions[rep][ch];
                int targetClass = classMap[targetOld];
                if (targetClass != newSinkClass) {
                    finalTrans[fid][ch] = finalMap[targetClass];
                }
            }
        }

        _transitions = std::move(finalTrans);
        _accepting = std::move(finalAcc);
        _startState = finalStart;
        _states.clear();
    }

    void DFA::invert() {
        if (_transitions.empty()) return;

        int N = _transitions.size();
        std::vector<std::map<char, std::vector<int> > > rev_adj(N);
        for (int id = 0; id < N; ++id) {
            for (auto const& [ch, next]: _transitions[id]) {
                if (next != -1) rev_adj[next][ch].push_back(id);
            }
        }

        // Алгоритм построения подмножеств
        using StateSet = std::set<int>;
        std::map<StateSet, int> dfa_mapping;

        std::vector<std::map<char, int> > new_transitions;
        std::vector<bool> new_accepting;

        StateSet start_set;
        for (int i = 0; i < N; ++i) {
            if (_accepting[i]) start_set.insert(i);
        }

        dfa_mapping[start_set] = 0;
        new_transitions.emplace_back();
        new_accepting.push_back(start_set.count(_startState));

        // Используем индекс для обхода (как очередь)
        int head = 0;
        std::vector<StateSet> queue = {start_set};

        while (head < queue.size()) {
            StateSet current = queue[head];

            std::set<char> alphabet;
            for (int s: current) {
                for (auto const& [ch, _]: rev_adj[s]) alphabet.insert(ch);
            }

            for (char ch: alphabet) {
                StateSet next_set;
                for (int s: current) {
                    if (rev_adj[s].count(ch)) {
                        for (int prev: rev_adj[s].at(ch)) next_set.insert(prev);
                    }
                }

                if (!next_set.empty()) {
                    if (dfa_mapping.find(next_set) == dfa_mapping.end()) {
                        dfa_mapping[next_set] = new_transitions.size();
                        new_transitions.emplace_back();
                        new_accepting.push_back(next_set.count(_startState));
                        queue.push_back(next_set);
                    }
                    new_transitions[head][ch] = dfa_mapping[next_set];
                }
            }
            head++;
        }

        _transitions = std::move(new_transitions);
        _accepting = std::move(new_accepting);
        _startState = 0;
        _states.clear();
    }

    DFA DFA::intersectWith(const DFA& other) const {
        DFA result;
        if (this->_startState == -1 || other._startState == -1) {
            return result; // пересечение с пустым языком = пустой язык
        }

        std::map<std::pair<int, int>, int> pairToId;
        std::queue<std::pair<int, int> > q;

        auto startPair = std::make_pair(this->_startState, other._startState);
        pairToId[startPair] = 0;
        q.push(startPair);

        result._startState = 0;
        result._transitions.emplace_back();
        result._accepting.push_back(this->isAccepting(startPair.first) && other.isAccepting(startPair.second)); // &&

        while (!q.empty()) {
            auto currentPair = q.front();
            q.pop();
            int currentId = pairToId[currentPair];

            for (int c = 32; c <= 126; ++c) {
                char ch = static_cast<char>(c);
                int next1 = this->nextState(currentPair.first, ch);
                int next2 = other.nextState(currentPair.second, ch);

                // Если хотя бы один автомат переходит в ошибку, пересечение тоже в ошибке
                if (next1 == -1 || next2 == -1) {
                    continue;
                }

                auto nextPair = std::make_pair(next1, next2);
                if (pairToId.find(nextPair) == pairToId.end()) {
                    int newId = result._transitions.size();
                    pairToId[nextPair] = newId;
                    result._transitions.emplace_back();
                    result._accepting.push_back(this->isAccepting(next1) && other.isAccepting(next2)); //&&
                    q.push(nextPair);
                }
                result._transitions[currentId][ch] = pairToId[nextPair];
            }
        }

        return result;
    }

    std::string DFA::dumpDot() const {
        std::string dot = "digraph DFA {\n";
        dot += "rankdir=LR;\n";
        dot += "node [shape=circle];\n";

        for (size_t i = 0; i < _states.size(); ++i) {
            if (_accepting[i]) {
                dot += "node" + std::to_string(i) + " [shape=doublecircle];\n";
            } else {
                dot += "node" + std::to_string(i) + " [shape=circle];\n";
            }
        }

        for (size_t i = 0; i < _transitions.size(); ++i) {
            std::map<int, std::string> edges;
            for (auto& kv: _transitions[i]) {
                if (kv.second == -1) continue;

                if (!edges[kv.second].empty()) {
                    if (edges[kv.second].length() < 30) {
                        edges[kv.second] += ",";
                        edges[kv.second] += kv.first;
                    }
                } else {
                    edges[kv.second] += kv.first;
                }
            }

            for (auto& edge: edges) {
                std::string label = edge.second;
                if (label.length() > 30) {
                    label += "..."; // Оптимизация
                }

                size_t pos = 0;
                while ((pos = label.find('\"', pos)) != std::string::npos) {
                    label.replace(pos, 1, "\\\"");
                    pos += 2;
                }
                pos = 0;
                while ((pos = label.find('\\', pos)) != std::string::npos) {
                    if (pos + 1 < label.length() && label[pos + 1] == '"') {
                        pos += 2;
                        continue;
                    }
                    label.replace(pos, 1, "\\\\");
                    pos += 2;
                }

                dot += "node" + std::to_string(i) + " -> node" + std::to_string(edge.first) +
                        " [label=\"" + label + "\"];\n";
            }
        }
        dot += "}\n";
        return dot;
    }

    bool DFA::isEquivalent(const DFA& other) const {
        DFA d1 = *this;
        DFA d2 = other;
        d1.minimize();
        d2.minimize();

        if (d1._startState == -1 && d2._startState == -1) return true;
        if (d1._startState == -1 || d2._startState == -1) return false;

        std::queue<std::pair<int, int> > q;
        std::set<std::pair<int, int> > visited;

        q.push({d1._startState, d2._startState});
        visited.insert({d1._startState, d2._startState});

        while (!q.empty()) {
            auto [u, v] = q.front();
            q.pop();

            if (d1.isAccepting(u) != d2.isAccepting(v)) return false;

            for (int c = 32; c <= 126; ++c) {
                char ch = static_cast<char>(c);
                int next1 = d1.nextState(u, ch);
                int next2 = d2.nextState(v, ch);

                if (next1 == -1 && next2 == -1) continue;
                if (next1 == -1 || next2 == -1) return false;

                std::pair<int, int> nextPair = {next1, next2};
                if (visited.find(nextPair) == visited.end()) {
                    visited.insert(nextPair);
                    q.push(nextPair);
                }
            }
        }
        return true;
    }
}
