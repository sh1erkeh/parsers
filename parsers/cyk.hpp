#pragma once

#include "grammar.hpp"

#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>

class CYK : public AbstractContextFreeParser {
    ContextFreeGrammar grammar_;
    std::vector<std::tuple<NonTerminal, NonTerminal, NonTerminal>> binary_rules_;

public:
    void Fit(const ContextFreeGrammar& grammar) override;
    bool Predict(const std::string& word) override;
};
