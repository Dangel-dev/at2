#ifndef REGEXDFA_AST_H
#define REGEXDFA_AST_H

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace regexDFA {
    struct LeafInfo {
        char c = 0;
        bool isDot = false;
        bool isEnd = false;
    };

    class ASTNode {
    public:
        virtual ~ASTNode() = default;

        virtual void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) = 0;

        virtual void computeFollowpos(std::map<int, std::set<int> >& followposMap) const = 0;

        virtual bool nullable() const = 0;

        virtual std::set<int> firstpos() const = 0;

        virtual std::set<int> lastpos() const = 0;

        // Рекурсивное копирование внутрь дерева
        virtual std::shared_ptr<ASTNode> clone() const = 0;

        // Graphviz
        virtual std::string dumpDot(int& nodeId, std::string& edges) const = 0;
    };

    using ASTNodePtr = std::shared_ptr<ASTNode>;

    class CharNode : public ASTNode {
        char _c;
        bool _isDot;
        int _positionId = -1;

    public:
        explicit CharNode(char c, bool isDot = false) : _c(c), _isDot(isDot) {}

        char getChar() const { return _c; }
        bool isDot() const { return _isDot; }
        int getPositionId() const { return _positionId; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _positionId = currentPos++;
            leafMap[_positionId] = LeafInfo{_c, _isDot, false};
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override {}

        bool nullable() const override { return false; }
        std::set<int> firstpos() const override { return {_positionId}; }
        std::set<int> lastpos() const override { return {_positionId}; }
        ASTNodePtr clone() const override { return std::make_shared<CharNode>(_c, _isDot); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class EndNode : public ASTNode {
        int _positionId = -1;

    public:
        EndNode() = default;

        int getPositionId() const { return _positionId; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _positionId = currentPos++;
            leafMap[_positionId] = LeafInfo{'\0', false, true};
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override {}

        bool nullable() const override { return false; }
        std::set<int> firstpos() const override { return {_positionId}; }
        std::set<int> lastpos() const override { return {_positionId}; }
        ASTNodePtr clone() const override { return std::make_shared<EndNode>(); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class ConcatNode : public ASTNode {
        ASTNodePtr _left;
        ASTNodePtr _right;

    public:
        ConcatNode(ASTNodePtr left, ASTNodePtr right) : _left(std::move(left)), _right(std::move(right)) {}

        ASTNodePtr getLeft() const { return _left; }
        ASTNodePtr getRight() const { return _right; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _left->assignPositions(currentPos, leafMap);
            _right->assignPositions(currentPos, leafMap);
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override;

        bool nullable() const override { return _left->nullable() && _right->nullable(); }

        std::set<int> firstpos() const override;

        std::set<int> lastpos() const override;

        ASTNodePtr clone() const override { return std::make_shared<ConcatNode>(_left->clone(), _right->clone()); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class OrNode : public ASTNode {
        ASTNodePtr _left;
        ASTNodePtr _right;

    public:
        OrNode(ASTNodePtr left, ASTNodePtr right) : _left(std::move(left)), _right(std::move(right)) {}

        ASTNodePtr getLeft() const { return _left; }
        ASTNodePtr getRight() const { return _right; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _left->assignPositions(currentPos, leafMap);
            _right->assignPositions(currentPos, leafMap);
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override;

        bool nullable() const override { return _left->nullable() || _right->nullable(); }

        std::set<int> firstpos() const override;

        std::set<int> lastpos() const override;

        ASTNodePtr clone() const override { return std::make_shared<OrNode>(_left->clone(), _right->clone()); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class PlusNode : public ASTNode {
        ASTNodePtr _child;

    public:
        explicit PlusNode(ASTNodePtr child) : _child(std::move(child)) {}

        ASTNodePtr getChild() const { return _child; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _child->assignPositions(currentPos, leafMap);
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override;

        bool nullable() const override { return _child->nullable(); }
        std::set<int> firstpos() const override { return _child->firstpos(); }
        std::set<int> lastpos() const override { return _child->lastpos(); }
        ASTNodePtr clone() const override { return std::make_shared<PlusNode>(_child->clone()); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class OptionNode : public ASTNode {
        ASTNodePtr _child;

    public:
        explicit OptionNode(ASTNodePtr child) : _child(std::move(child)) {}

        ASTNodePtr getChild() const { return _child; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _child->assignPositions(currentPos, leafMap);
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override;

        bool nullable() const override { return true; }
        std::set<int> firstpos() const override { return _child->firstpos(); }
        std::set<int> lastpos() const override { return _child->lastpos(); }
        ASTNodePtr clone() const override { return std::make_shared<OptionNode>(_child->clone()); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };

    class CaptureNode : public ASTNode {
        ASTNodePtr _child;
        std::string _name;

    public:
        CaptureNode(ASTNodePtr child, std::string name) : _child(std::move(child)), _name(std::move(name)) {}

        ASTNodePtr getChild() const { return _child; }
        const std::string& getName() const { return _name; }

        void assignPositions(int& currentPos, std::map<int, LeafInfo>& leafMap) override {
            _child->assignPositions(currentPos, leafMap);
        }

        void computeFollowpos(std::map<int, std::set<int> >& followposMap) const override {
            _child->computeFollowpos(followposMap);
        }

        bool nullable() const override { return _child->nullable(); }
        std::set<int> firstpos() const override { return _child->firstpos(); }
        std::set<int> lastpos() const override { return _child->lastpos(); }
        ASTNodePtr clone() const override { return std::make_shared<CaptureNode>(_child->clone(), _name); }

        std::string dumpDot(int& nodeId, std::string& edges) const override;
    };
}

#endif // REGEXDFA_AST_H
