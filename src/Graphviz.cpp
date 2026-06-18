#include "regexDFA/Graphviz.h"
#include "regexDFA/AST.h"
#include <fstream>
#include <iostream>
#include <cstdlib>

namespace regexDFA {

void Graphviz::exportToFile(const std::string& filename, const std::string& dotContent) {
    std::ofstream out(filename);
    if (out.is_open()) {
        out << dotContent;
        out.close();
        
        std::string pngFilename = filename + ".png";
        std::string command = "dot -Tpng " + filename + " -o " + pngFilename;
        int res = std::system(command.c_str());
        if (res != 0) {
            std::cerr << "Warning: Graphviz execution failed. Ensure 'dot' is in your PATH.\n";
        } else {
            std::cout << "Generated Graphviz image: " << pngFilename << "\n";
        }
    } else {
        std::cerr << "Failed to open " << filename << " for writing Graphviz dot file.\n";
    }
}

void Graphviz::exportAST(const std::string& filename, const std::shared_ptr<class ASTNode>& root) {
    if (!root) return;
    std::string edges;
    int nodeId = 0;
    std::string dot = "digraph AST {\n";
    root->dumpDot(nodeId, edges);
    dot += edges;
    dot += "}\n";
    exportToFile(filename, dot);
}

} // namespace regexDFA
