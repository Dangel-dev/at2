#ifndef REGEXDFA_GRAPHVIZ_H
#define REGEXDFA_GRAPHVIZ_H

#include <memory>
#include <string>

namespace regexDFA {
    class Graphviz {
    public:
        // Утилиты для экспорта в DOT
        static void exportToFile(const std::string& filename, const std::string& dotContent);
        static void exportAST(const std::string& filename, const std::shared_ptr<class ASTNode>& root);
    };
}

#endif // REGEXDFA_GRAPHVIZ_H
