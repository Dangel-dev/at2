#ifndef REGEXDFA_MATCH_H
#define REGEXDFA_MATCH_H

#include <map>
#include <string>
#include <utility>

namespace regexDFA {
    struct Match {
        bool isMatch = false;
        int startPos = -1;
        int length = 0;

        std::map<std::string, std::pair<int, int> > groups;

        // Доступ к именованным группам захвата
        std::pair<int, int> operator[](const std::string& name) const {
            auto it = groups.find(name);
            if (it != groups.end()) {
                return it->second;
            }
            return {-1, -1};
        }

        auto begin() const { return groups.begin(); }
        auto end() const { return groups.end(); }
    };
}

#endif // REGEXDFA_MATCH_H
