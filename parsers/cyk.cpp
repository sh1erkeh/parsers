#include "cyk.hpp"

#include <vector>
#include <unordered_set>

void CYK::Fit(const ContextFreeGrammar& grammar) {
    grammar_ = grammar;
    grammar_.ToChomskyNormalForm();
    binary_rules_.clear();

    for (const Rule& rule : grammar_.GetRules()) {
        const auto& rhs = rule.GetRhs();
        if (rhs.size() == 2 && IsNonTerminal(rhs[0]) && IsNonTerminal(rhs[1])) {
            binary_rules_.emplace_back(
                std::get<NonTerminal>(rule.GetLhs()[0]),
                std::get<NonTerminal>(rhs[0]),
                std::get<NonTerminal>(rhs[1])
            );
        }
    }
}

bool CYK::Predict(const std::string& word) {
    if (word.empty()) {
        for (const Rule& rule : grammar_.GetRules()) {
            if (rule.IsEpsilon()) {
                return true;
            }
        }
        return false;
    }

    std::vector<std::vector<std::unordered_set<NonTerminal>>> dp(
        word.size(), std::vector<std::unordered_set<NonTerminal>>(word.size() + 1)
    );

    for (size_t i = 0; i < word.size(); ++i) {
        for (const Rule& rule : grammar_.GetRules()) {
            const auto& rhs = rule.GetRhs();
            if (rhs.size() == 1
                    && std::get<Terminal>(rhs[0]).GetValue() == static_cast<uint16_t>(word[i])) {
                dp[i][1].insert(std::get<NonTerminal>(rule.GetLhs()[0]));
            }
        }
    }

    for (size_t len = 2; len <= word.size(); ++len) {
        for (size_t i = 0; i <= word.size() - len; ++i) {
            for (size_t k = 1; k < len; ++k) {
                for (const auto& [A, B, C] : binary_rules_) {
                    if (dp[i][k].find(B) != dp[i][k].end()
                            && dp[i + k][len - k].find(C) != dp[i + k][len - k].end()) {
                        dp[i][len].insert(A);
                    }
                }
            }
        }
    }

    return dp[0][word.size()].find(grammar_.GetStartSymbol()) != dp[0][word.size()].end();
}
