#include "regexDFA/AST.h"

namespace regexDFA {
    static std::set<int> mergeSets(const std::set<int>& s1, const std::set<int>& s2) {
        std::set<int> res = s1;
        res.insert(s2.begin(), s2.end());
        return res;
    }

    std::set<int> ConcatNode::firstpos() const {
        if (_left->nullable()) {
            return mergeSets(_left->firstpos(), _right->firstpos());
        }
        return _left->firstpos();
    }

    void ConcatNode::computeFollowpos(std::map<int, std::set<int>>& followposMap) const {
        _left->computeFollowpos(followposMap);
        _right->computeFollowpos(followposMap);

        auto lastposLeft = _left->lastpos();
        auto firstposRight = _right->firstpos();
        for (int i: lastposLeft) {
            followposMap[i].insert(firstposRight.begin(), firstposRight.end());
        }
    }

    std::set<int> ConcatNode::lastpos() const {
        if (_right->nullable()) {
            return mergeSets(_left->lastpos(), _right->lastpos());
        }
        return _right->lastpos();
    }

    std::set<int> OrNode::firstpos() const {
        return mergeSets(_left->firstpos(), _right->firstpos());
    }

    void OrNode::computeFollowpos(std::map<int, std::set<int> >& followposMap) const {
        _left->computeFollowpos(followposMap);
        _right->computeFollowpos(followposMap);
    }

    std::set<int> OrNode::lastpos() const {
        return mergeSets(_left->lastpos(), _right->lastpos());
    }

    void PlusNode::computeFollowpos(std::map<int, std::set<int> >& followposMap) const {
        _child->computeFollowpos(followposMap);

        auto lastChild = _child->lastpos();
        auto firstChild = _child->firstpos();
        for (int i: lastChild) {
            followposMap[i].insert(firstChild.begin(), firstChild.end());
        }
    }

    void OptionNode::computeFollowpos(std::map<int, std::set<int> >& followposMap) const {
        _child->computeFollowpos(followposMap);
    }

    //Graphviz

    std::string CharNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        std::string label = _isDot ? "." : std::string(1, _c);

        if (label == "\"") label = "\\\"";
        if (label == "\\") label = "\\\\";

        edges += name + " [label=\"Char(" + label + ") id=" + std::to_string(_positionId) + "\", shape=box];\n";
        return name;
    }

    std::string EndNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"End(#) id=" + std::to_string(_positionId) + "\", shape=doublecircle];\n";
        return name;
    }

    std::string ConcatNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"Concat\"];\n";
        std::string l = _left->dumpDot(nodeId, edges);
        std::string r = _right->dumpDot(nodeId, edges);
        edges += name + " -> " + l + ";\n";
        edges += name + " -> " + r + ";\n";
        return name;
    }

    std::string OrNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"Or(|)\"];\n";
        std::string l = _left->dumpDot(nodeId, edges);
        std::string r = _right->dumpDot(nodeId, edges);
        edges += name + " -> " + l + ";\n";
        edges += name + " -> " + r + ";\n";
        return name;
    }

    std::string PlusNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"Plus(+)\"];\n";
        std::string childName = _child->dumpDot(nodeId, edges);
        edges += name + " -> " + childName + ";\n";
        return name;
    }

    std::string OptionNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"Option(?)\"];\n";
        std::string childName = _child->dumpDot(nodeId, edges);
        edges += name + " -> " + childName + ";\n";
        return name;
    }

    std::string CaptureNode::dumpDot(int& nodeId, std::string& edges) const {
        int id = nodeId++;
        std::string name = "node" + std::to_string(id);
        edges += name + " [label=\"Capture(<" + _name + ">)\", color=blue];\n";
        std::string childName = _child->dumpDot(nodeId, edges);
        edges += name + " -> " + childName + ";\n";
        return name;
    }
}
