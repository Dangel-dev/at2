#include "regexDFA/NFA.h"

namespace regexDFA {
    int NFA::newState(NFATransitionType type, char c) {
        int id = _states.size();
        NFAState s;
        s.id = id;
        s.type = type;
        s.c = c;
        _states.push_back(s);
        return id;
    }

    void NFA::patch(const std::vector<UnresolvedEdge>& out, int targetId) {
        for (auto e: out) {
            if (e.edgeNum == 1) _states[e.stateId].out1 = targetId;
            else _states[e.stateId].out2 = targetId;
        }
    }

    NFAFragment NFA::build(ASTNodePtr node) {
        if (auto charNode = std::dynamic_pointer_cast<CharNode>(node)) {
            int s = newState(charNode->isDot() ? NFATransitionType::DOT : NFATransitionType::CHAR, charNode->getChar());
            return {s, {{s, 1}}};
        }
        if (auto concatNode = std::dynamic_pointer_cast<ConcatNode>(node)) {
            NFAFragment left = build(concatNode->getLeft());
            NFAFragment right = build(concatNode->getRight());
            patch(left.out, right.start);
            return {left.start, right.out};
        }
        if (auto orNode = std::dynamic_pointer_cast<OrNode>(node)) {
            NFAFragment left = build(orNode->getLeft());
            NFAFragment right = build(orNode->getRight());
            int s = newState(NFATransitionType::SPLIT);
            _states[s].out1 = left.start;
            _states[s].out2 = right.start;
            auto out = left.out;
            out.insert(out.end(), right.out.begin(), right.out.end());
            return {s, out};
        }
        if (auto plusNode = std::dynamic_pointer_cast<PlusNode>(node)) {
            NFAFragment child = build(plusNode->getChild());
            int s = newState(NFATransitionType::SPLIT);
            _states[s].out1 = child.start;
            patch(child.out, s);
            return {child.start, {{s, 2}}};
        }
        if (auto optNode = std::dynamic_pointer_cast<OptionNode>(node)) {
            NFAFragment child = build(optNode->getChild());
            int s = newState(NFATransitionType::SPLIT);
            _states[s].out1 = child.start;
            auto out = child.out;
            out.push_back({s, 2});
            return {s, out};
        }
        if (auto capNode = std::dynamic_pointer_cast<CaptureNode>(node)) {
            int startCap = newState(NFATransitionType::EPSILON);
            _states[startCap].capture = {CaptureActionType::START_CAPTURE, capNode->getName()};

            NFAFragment child = build(capNode->getChild());
            _states[startCap].out1 = child.start;

            int endCap = newState(NFATransitionType::EPSILON);
            _states[endCap].capture = {CaptureActionType::END_CAPTURE, capNode->getName()};

            patch(child.out, endCap);

            return {startCap, {{endCap, 1}}};
        }
        if (auto endNode = std::dynamic_pointer_cast<EndNode>(node)) {
            int s = newState(NFATransitionType::EPSILON);
            return {s, {{s, 1}}};
        }

        return {-1, {}};
    }

    NFA::NFA(ASTNodePtr root) {
        if (!root) return;
        NFAFragment frag = build(root);
        _startState = frag.start;

        int matchState = newState(NFATransitionType::MATCH);
        patch(frag.out, matchState);
    }

    std::string NFA::dumpDot() const {
        std::string dot = "digraph NFA {\n";
        dot += "rankdir=LR;\n";
        dot += "node [shape=circle];\n";

        for (const auto& s: _states) {
            std::string label = "S" + std::to_string(s.id);
            std::string shape = "circle";
            if (s.type == NFATransitionType::MATCH) shape = "doublecircle";
            dot += "node" + std::to_string(s.id) + " [shape=" + shape + ", label=\"" + label + "\"];\n";
        }

        dot += "start [shape=point];\n";
        dot += "start -> node" + std::to_string(_startState) + ";\n";

        for (const auto& s: _states) {
            std::string label1, label2;
            switch (s.type) {
                case NFATransitionType::CHAR:
                    label1 = std::string(1, s.c);
                    break;
                case NFATransitionType::DOT:
                    label1 = "ANY";
                    break;
                case NFATransitionType::EPSILON:
                    if (s.capture.type == CaptureActionType::START_CAPTURE) {
                        label1 = "e (START<" + s.capture.name + ">)";
                    } else if (s.capture.type == CaptureActionType::END_CAPTURE) {
                        label1 = "e (END<" + s.capture.name + ">)";
                    } else {
                        label1 = "e";
                    }
                    break;
                case NFATransitionType::SPLIT:
                    label1 = "e";
                    label2 = "e";
                    break;
                case NFATransitionType::MATCH:
                    continue;
            }

            if (s.out1 != -1) {
                dot += "node" + std::to_string(s.id) + " -> node" + std::to_string(s.out1) + " [label=\"" + label1 +
                        "\"];\n";
            }
            if (s.out2 != -1) {
                dot += "node" + std::to_string(s.id) + " -> node" + std::to_string(s.out2) + " [label=\"" + label2 +
                        "\"];\n";
            }
        }

        dot += "}\n";
        return dot;
    }
}
