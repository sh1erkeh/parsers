#include "earley.hpp"

#include <iostream>

void Earley::Fit(const ContextFreeGrammar& grammar) {
    grammar_ = grammar;
    rules_.clear();

    for (const Rule& rule : grammar_.GetRules()) {
        rules_[std::get<NonTerminal>(rule.GetLhs()[0])].push_back(&rule);
    }
}

void Earley::Scan(size_t j, const std::vector<Terminal>& input) {
    if (j == 0) {
        return;
    }

    for (const Situation& situation : chart_[j - 1]) {
        const auto& rhs = situation.rule->GetRhs();

        if (situation.dot < rhs.size() && IsTerminal(rhs[situation.dot])
                && std::get<Terminal>(rhs[situation.dot]) == input[j - 1]) {
            Situation new_situation{situation.rule, situation.dot + 1, situation.start};
            chart_[j].insert(new_situation);
        }
    }
}

void Earley::Predict(size_t j) {
    for (const Situation& situation : chart_[j]) {
        const auto& rhs = situation.rule->GetRhs();

        if (situation.dot < rhs.size() && IsNonTerminal(rhs[situation.dot])) {
            auto it = rules_.find(std::get<NonTerminal>(rhs[situation.dot]));
            if (it != rules_.end()) {
                for (const Rule* new_rule : it->second) {
                    Situation new_situation{new_rule, 0, j};
                    chart_[j].insert(new_situation);
                }
            }
        }
    }
}

void Earley::Complete(size_t j) {
    for (const Situation& situation : chart_[j]) {
        if (situation.dot != situation.rule->GetRhs().size()) {
            continue;
        }

        for (const Situation& s : chart_[situation.start]) {
            const auto& s_rhs = s.rule->GetRhs();

            if (s.dot < s_rhs.size() && IsNonTerminal(s_rhs[s.dot])
                    && std::get<NonTerminal>(s_rhs[s.dot]) == std::get<NonTerminal>(situation.rule->GetLhs()[0])) {
                Situation new_situation{s.rule, s.dot + 1, s.start};
                chart_[j].insert(new_situation);
            }
        }
    }
}

bool Earley::Predict(const std::string& word) {
    std::vector<Terminal> input;
    for (char c : word) {
        input.push_back(Terminal(c));
    }

    chart_.clear();
    chart_.resize(input.size() + 1);

    for (const Rule* rule : rules_[grammar_.GetStartSymbol()]) {
        Situation init_situation{rule, 0, 0};
        chart_[0].insert(init_situation);
    }

    for (size_t j = 0; j <= input.size(); ++j) {
        Scan(j, input);

        bool changed = false;
        do {
            size_t old_size = chart_[j].size();

            Complete(j);
            Predict(j);

            changed = chart_[j].size() != old_size;
        } while (changed);
    }

    for (const Situation& situation : chart_[input.size()]) {
        if (situation.dot == situation.rule->GetRhs().size()
                && situation.start == 0
                && std::get<NonTerminal>(situation.rule->GetLhs()[0]) == grammar_.GetStartSymbol()) {
            return true;
        }
    }

    return false;
}
