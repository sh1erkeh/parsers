#pragma once

#include "grammar.hpp"

#include <vector>
#include <unordered_set>
#include <unordered_map>

class Earley : public AbstractContextFreeParser {
    struct Situation {
        const Rule* rule;
        size_t dot;
        size_t start;

        struct Hash {
            size_t operator()(const Situation& s) const {
                return ((std::hash<const Rule*>()(s.rule) * 31) + std::hash<size_t>()(s.dot)) * 31 + std::hash<size_t>()(s.start);
            }
        };

        bool operator==(const Situation& other) const {
            return rule == other.rule && dot == other.dot && start == other.start;
        }
    };

    using SituationSet = std::unordered_set<Situation, Situation::Hash>;

    ContextFreeGrammar grammar_;
    std::vector<SituationSet> chart_;
    std::unordered_map<NonTerminal, std::vector<const Rule*>> rules_;

    void Scan(size_t j, const std::vector<Terminal>& input);
    void Predict(size_t j);
    void Complete(size_t j);

public:
    void Fit(const ContextFreeGrammar& grammar) override;
    bool Predict(const std::string& word) override;
};
