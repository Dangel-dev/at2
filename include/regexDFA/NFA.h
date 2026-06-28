#ifndef REGEXDFA_NFA_H
#define REGEXDFA_NFA_H

#include <memory>
#include <string>
#include <vector>
#include "regexDFA/AST.h"

namespace regexDFA {
    enum class NFATransitionType {
        CHAR,
        EPSILON,
        SPLIT,
        MATCH,
        DOT
    };

    enum class CaptureActionType {
        NONE,
        START_CAPTURE,
        END_CAPTURE
    };

    struct CaptureAction {
        CaptureActionType type = CaptureActionType::NONE;
        std::string name = "";
    };

    struct NFAState {
        int id;
        NFATransitionType type;
        char c = 0; // Для типа CHAR
        int out1 = -1;
        int out2 = -1;
        CaptureAction capture;
    };

    // Вспомогательное
    struct UnresolvedEdge {
        int stateId;
        int edgeNum;
    };

    struct NFAFragment {
        int start;
        std::vector<UnresolvedEdge> out;
    };

    class NFA {
        std::vector<NFAState> _states;
        int _startState = -1;

        int newState(NFATransitionType type, char c = 0);

        void patch(const std::vector<UnresolvedEdge>& out, int targetId);

        NFAFragment build(ASTNodePtr node);

    public:
        explicit NFA(ASTNodePtr root);

        int getStartState() const { return _startState; }
        const NFAState& getState(int id) const { return _states[id]; }
        const std::vector<NFAState>& getStates() const { return _states; }

        std::string dumpDot() const;
    };
}

#endif // REGEXDFA_NFA_H
