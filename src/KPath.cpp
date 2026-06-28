#include "regexDFA/KPath.h"

namespace regexDFA {
    KPath::RString KPath::RString::Char(char c) {
        std::string s(1, c);
        if (c == '|' || c == '*' || c == '+' || c == '?' || c == '(' || c == ')' || c == '{' || c == '}' || c == '.' ||
            c == '&' || c == '<' || c == '>') {
            s = "&" + s;
        }
        return {RType::CHAR, s};
    }

    std::string KPath::RString::toStr() const {
        if (type == RType::EMPTY_SET) return "/empty";
        if (type == RType::EPSILON) return "";
        return s;
    }

    KPath::RString KPath::makeUnion(const RString& a, const RString& b) {
        if (a.isEmptySet()) return b;
        if (b.isEmptySet()) return a;
        if (a.s == b.s && a.type == b.type) return a;

        // a | e  -> a?
        if (a.isEpsilon()) return makeOption(b);
        if (b.isEpsilon()) return makeOption(a);

        // a? | a -> a
        if (a.type == RType::OPTION && a.s.substr(0, a.s.length() - 1) == b.s) return a;
        if (b.type == RType::OPTION && b.s.substr(0, b.s.length() - 1) == a.s) return b;

        return {RType::UNION, a.s + "|" + b.s};
    }

    KPath::RString KPath::makeConcat(const RString& a, const RString& b) {
        if (a.isEmptySet() || b.isEmptySet()) return RString::EmptySet();
        if (a.isEpsilon()) return b;
        if (b.isEpsilon()) return a;

        std::string sa = a.s;
        if (a.type == RType::UNION) sa = "(" + sa + ")";

        std::string sb = b.s;
        if (b.type == RType::UNION) sb = "(" + sb + ")";

        return {RType::CONCAT, sa + sb};
    }

    KPath::RString KPath::makeStar(const RString& a) {
        if (a.isEmptySet() || a.isEpsilon()) return RString::Epsilon();
        if (a.type == RType::STAR) return a;

        std::string sa = a.s;
        if (a.type == RType::UNION || a.type == RType::CONCAT || a.type == RType::OPTION) sa = "(" + sa + ")";

        return {RType::STAR, "(" + sa + "+)?"};
    }

    KPath::RString KPath::makeOption(const RString& a) {
        if (a.isEmptySet() || a.isEpsilon()) return RString::Epsilon();
        if (a.type == RType::OPTION || a.type == RType::STAR) return a;

        std::string sa = a.s;
        if (a.type == RType::UNION || a.type == RType::CONCAT) sa = "(" + sa + ")";

        return {RType::OPTION, sa + "?"};
    }

    std::string KPath::restoreRegex(const DFA& dfa) {
        int n = static_cast<int>(dfa.getStateCount());
        if (n == 0) return "";

        int start = dfa.getStartState();
        if (start < 0 || start >= n) return "";

        const auto& trans = dfa.getTransitions();
        const auto& acc = dfa.getAcceptingStates();

        // R[i][j] - матрица регулярных выражений переходов из i в j
        std::vector<std::vector<RString> > R(n, std::vector<RString>(n, RString::EmptySet()));

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                RString r = RString::EmptySet();
                if (i == j) r = RString::Epsilon();

                for (auto const& [ch, nextState]: trans[i]) {
                    if (nextState == j) {
                        RString c = RString::Char(ch);
                        r = makeUnion(r, c);
                    }
                }
                R[i][j] = r;
            }
        }

        for (int k = 0; k < n; ++k) {
            std::vector<std::vector<RString> > R_next(n, std::vector<RString>(n, RString::EmptySet()));
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    // R_next[i][j] = R[i][j] | (R[i][k] (R[k][k]*) R[k][j])
                    RString path1 = R[i][j];
                    RString loop = makeStar(R[k][k]);
                    RString path2 = makeConcat(R[i][k], makeConcat(loop, R[k][j]));
                    R_next[i][j] = makeUnion(path1, path2);
                }
            }
            R = std::move(R_next);
        }

        RString result = RString::EmptySet();
        for (int i = 0; i < n; ++i) {
            if (acc[i]) {
                result = makeUnion(result, R[start][i]);
            }
        }

        if (result.isEmptySet()) return "";
        return result.toStr();
    }
}
