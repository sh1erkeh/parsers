#include "grammar.hpp"
#include <sstream>
#include <stdexcept>
#include <algorithm>

/**********************************************************************************
************************************* Token ***************************************
**********************************************************************************/

bool IsNonTerminal(const Token& token) {
    return std::holds_alternative<NonTerminal>(token);
}

bool IsTerminal(const Token& token) {
    return std::holds_alternative<Terminal>(token);
}

uint16_t TokenToUint16t(const Token& token) {
    return std::visit([](const auto& t) -> uint16_t {
        return t.GetValue();
    }, token);
}

std::string TokenToString(const Token& token) {
    return std::visit([](const auto& t) -> std::string {
        using T = std::decay_t<decltype(t)>;
        if constexpr (std::is_same_v<T, NonTerminal>) {
            uint16_t value = t.GetValue();
            if (value <= 26) {
                return std::string(1, 'A' + value - 1);
            } else {
                std::string result;
                value--;
                while (value >= 26) {
                    result = static_cast<char>('A' + (value % 26)) + result;
                    value = value / 26 - 1;
                }
                result = static_cast<char>('A' + value) + result;
                return result;
            }
        } else if constexpr (std::is_same_v<T, Terminal>) {
            uint16_t value = t.GetValue();
            if (value >= 32 && value <= 126) {
                return std::string(1, static_cast<char>(value));
            } else {
                return "{" + std::to_string(value) + "}";
            }
        }
    }, token);
}

std::ostream& operator<<(std::ostream& os, const NonTerminal& non_terminal) {
    return os << TokenToString(non_terminal);
}

std::ostream& operator<<(std::ostream& os, const Terminal& terminal) {
    return os << TokenToString(terminal);
}

std::ostream& operator<<(std::ostream& os, const Token& token) {
    return os << TokenToString(token);
}

/**********************************************************************************
************************************* Rule ****************************************
**********************************************************************************/

Rule::Rule(std::vector<Token> left, std::vector<Token> right) 
        : lhs_(std::move(left))
        , rhs_(std::move(right))
{}

std::string Rule::ToString() const {
    std::stringstream stream;

    for (size_t i = 0; i < lhs_.size(); ++i) {
        stream << (i > 0 ? " " + TokenToString(lhs_[i]) : TokenToString(lhs_[i]));
    }

    stream << " -> ";

    if (rhs_.empty()) {
        stream << "eps";
        return stream.str();
    }

    for (size_t i = 0; i < rhs_.size(); ++i) {
        stream << (i > 0 ? " " + TokenToString(rhs_[i]) : TokenToString(rhs_[i]));
    }
    return stream.str();
}

bool Rule::IsEpsilon() const {
    return rhs_.empty();
}

bool Rule::IsChain() const {
    return lhs_.size() == 1 && IsNonTerminal(lhs_[0]) && 
           rhs_.size() == 1 && IsNonTerminal(rhs_[0]);
}

bool Rule::IsContextFree() const {
    return lhs_.size() == 1 && IsNonTerminal(lhs_[0]);
}

/**********************************************************************************
*********************************** Grammar ***************************************
**********************************************************************************/

Grammar::Grammar() : start_symbol_('S') {
    non_terminals_.insert(NonTerminal('S'));
    rules_.push_back(Rule({NonTerminal('S')}, {}));
}

Grammar::Grammar(std::unordered_set<NonTerminal> non_terminals,
                 std::unordered_set<Terminal> terminals,
                 std::vector<Rule> rules,
                 NonTerminal start_symbol)
        : non_terminals_(std::move(non_terminals))
        , terminals_(std::move(terminals))
        , rules_(std::move(rules))
        , start_symbol_(start_symbol)
{
    if (!Validate()) {
        throw std::invalid_argument("Invalid rule set for arbitrary grammar");
    }
}

bool Grammar::Validate() const {
    if (non_terminals_.empty()) {
        return false;
    }
    if (non_terminals_.find(start_symbol_) == non_terminals_.end()) {
        return false;
    }

    for (const Rule& rule : rules_) {
        if (!rule.IsContextFree()) {
            return false;
        }
    }

    for (const auto& token : non_terminals_) {
        if (terminals_.find(Terminal(token.GetValue())) != terminals_.end()) {
            return false;
        }
    }

    return true;
}

ContextFreeGrammar::ContextFreeGrammar() 
        : Grammar()
{}

ContextFreeGrammar::ContextFreeGrammar(std::unordered_set<NonTerminal> non_terminals,
                                       std::unordered_set<Terminal> terminals,
                                       std::vector<Rule> rules,
                                       NonTerminal start_symbol)
        : Grammar(std::move(non_terminals), std::move(terminals),
                  std::move(rules), start_symbol)
{
    if (!Validate()) {
        throw std::invalid_argument("Invalid rule set for context-free grammar");
    }
}

bool ContextFreeGrammar::Validate() const {
    if (!Grammar::Validate()) {
        return false;
    }

    for (const Rule& rule : rules_) {
        if (!rule.IsContextFree()) {
            return false;
        }
    }

    return true;
}

/**********************************************************************************
****************************** CNF Conversion *************************************
**********************************************************************************/

NonTerminal ContextFreeGrammar::GenerateNewNonTerminal() {
    uint16_t symbol = 1;
    while (non_terminals_.count(NonTerminal(symbol)) > 0) {
        if (symbol == std::numeric_limits<uint16_t>::max()) {
            throw std::out_of_range("Can't make new non-literal");
        }
        ++symbol;
    }
    NonTerminal new_symbol(symbol);
    non_terminals_.insert(new_symbol);
    return new_symbol;
}

void ContextFreeGrammar::DeleteNonGeneratingSymbols() {
    std::unordered_set<NonTerminal> generating;

    for (bool changed = true; changed != false;) {
        changed = false;
        for (const Rule& rule : rules_) {
            if (generating.find(std::get<NonTerminal>(rule.GetLhs()[0])) != generating.end()) {
                continue;
            }

            bool all_generating = true;
            for (const Token& token : rule.GetRhs()) {
                if (IsNonTerminal(token)) {
                    if (generating.find(std::get<NonTerminal>(token)) == generating.end()) {
                        all_generating = false;
                        break;
                    }
                }
            }

            if (all_generating) {
                generating.insert(std::get<NonTerminal>(rule.GetLhs()[0]));
                changed = true;
            }
        }
    }

    std::vector<Rule> new_rules;
    for (const Rule& rule : rules_) {
        if (generating.find(std::get<NonTerminal>(rule.GetLhs()[0])) == generating.end()) {
            continue;
        }

        bool valid = true;
        for (const Token& token : rule.GetRhs()) {
            if (IsNonTerminal(token)) {
                if (generating.find(std::get<NonTerminal>(token)) == generating.end()) {
                    valid = false;
                    break;
                }
            }
        }
        if (valid) {
            new_rules.push_back(rule);
        }
    }

    rules_ = std::move(new_rules);
    non_terminals_ = std::move(generating);
}

void ContextFreeGrammar::DeleteUnreachableSymbols() {
    std::unordered_set<Token> reachable;
    reachable.insert(start_symbol_);

    for (bool changed = true; changed != false;) {
        changed = false;
        for (const Rule& rule : rules_) {
            if (reachable.find(rule.GetLhs()[0]) != reachable.end()) {
                for (const Token& token : rule.GetRhs()) {
                    if (reachable.insert(token).second) {
                        changed = true;
                    }
                }
            }
        }
    }

    std::unordered_set<NonTerminal> new_non_terminals;
    std::unordered_set<Terminal> new_terminals;

    for (const Token& token : reachable) {
        if (IsNonTerminal(token)) {
            new_non_terminals.insert(std::get<NonTerminal>(token));
        } else {
            new_terminals.insert(std::get<Terminal>(token));
        }
    }

    std::vector<Rule> new_rules;
    for (const Rule& rule : rules_) {
        if (reachable.find(rule.GetLhs()[0]) != reachable.end()) {
            new_rules.push_back(rule);
        }
    }

    non_terminals_ = std::move(new_non_terminals);
    terminals_ = std::move(new_terminals);
    rules_ = std::move(new_rules);
}

std::unordered_set<NonTerminal> ContextFreeGrammar::ComputeNullable() const {
    std::unordered_set<NonTerminal> nullable;

    for (bool changed = true; changed != false;) {
        changed = false;
        for (const Rule& rule : rules_) {
            if (rule.IsEpsilon()) {
                if (nullable.insert(std::get<NonTerminal>(rule.GetLhs()[0])).second) {
                    changed = true;
                }
            } else {
                bool all_nullable = true;
                for (const Token& token : rule.GetRhs()) {
                    if (IsTerminal(token) || 
                            nullable.find(std::get<NonTerminal>(token)) == nullable.end()) {
                        all_nullable = false;
                        break;
                    }
                }
                if (all_nullable 
                        && nullable.insert(std::get<NonTerminal>(rule.GetLhs()[0])).second) {
                    changed = true;
                }
            }
        }
    }

    return nullable;
}

void ContextFreeGrammar::HandleEmptyWord(bool was_nullable) {
    if (was_nullable) {
        NonTerminal new_start = GenerateNewNonTerminal();
        rules_.push_back(Rule({new_start}, {start_symbol_}));
        rules_.push_back(Rule({new_start}, {}));
        non_terminals_.insert(new_start);
        start_symbol_ = new_start;
    }
}

void ContextFreeGrammar::DeleteEpsilonRules() {
    std::unordered_set<NonTerminal> nullable = ComputeNullable();

    std::vector<Rule> new_rules;
    for (const Rule& rule : rules_) {
        if (!rule.IsEpsilon()) {
            const auto& rhs = rule.GetRhs();
            std::vector<size_t> nullable_positions;
            for (size_t i = 0; i < rhs.size(); ++i) {
                if (IsNonTerminal(rhs[i])
                        && nullable.find(std::get<NonTerminal>(rhs[i])) != nullable.end()) {
                    nullable_positions.push_back(i);
                }
            }

            std::unordered_set<std::string> generated_rhs;
            for (size_t mask = 0; mask < (1u << nullable_positions.size()); ++mask) {
                std::vector<Token> new_rhs;
                for (size_t i = 0; i < rhs.size(); ++i) {
                    bool skip = false;
                    for (size_t j = 0; j < nullable_positions.size(); ++j) {
                        if (i == nullable_positions[j] && (mask & (1u << j))) {
                            skip = true;
                            break;
                        }
                    }
                    if (!skip) {
                        new_rhs.push_back(rhs[i]);
                    }
                }
                if (!new_rhs.empty()) {
                    std::string rhs_str;
                    for (const auto& token : new_rhs) {
                        rhs_str += TokenToString(token) + " ";
                    }
                    if (generated_rhs.insert(rhs_str).second) {
                        new_rules.emplace_back(rule.GetLhs(), new_rhs);
                    }
                }
            }
        }
    }
    rules_ = std::move(new_rules);
}

void ContextFreeGrammar::DeleteChainRules() {
    std::unordered_map<NonTerminal, std::unordered_set<NonTerminal>> unit_pairs;
    for (const auto& nt : non_terminals_) {
        unit_pairs[nt].insert(nt);
    }

    for (bool changed = true; changed != false;) {
        changed = false;
        for (const Rule& rule : rules_) {
            if (rule.IsChain()) {
                const NonTerminal& a = std::get<NonTerminal>(rule.GetLhs()[0]);
                const NonTerminal& b = std::get<NonTerminal>(rule.GetRhs()[0]);
                for (const auto& c : unit_pairs[a]) {
                    if (unit_pairs[c].insert(b).second) {
                        changed = true;
                    }
                }
            }
        }
    }

    std::vector<Rule> new_rules;
    for (const Rule& rule : rules_) {
        if (!rule.IsChain()) {
            new_rules.push_back(rule);
        }
    }

    std::unordered_set<std::string> unique_rules;
    for (const auto& [a, b_set] : unit_pairs) {
        for (const NonTerminal& b : b_set) {
            for (const Rule& rule : rules_) {
                if (rule.GetLhs().size() == 1 
                        && IsNonTerminal(rule.GetLhs()[0]) 
                        && std::get<NonTerminal>(rule.GetLhs()[0]) == b 
                        && !rule.IsChain()) {
                    Rule new_rule(std::vector<Token>{a}, rule.GetRhs());
                    std::string rule_str = new_rule.ToString();
                    if (unique_rules.insert(rule_str).second) {
                        new_rules.push_back(new_rule);
                    }
                }
            }
        }
    }
    rules_ = std::move(new_rules);
}

void ContextFreeGrammar::DeleteNonChomskyRules(std::unordered_map<Terminal, NonTerminal>& terminal_map) {
    std::vector<Rule> new_rules;
    for (const auto& rule : rules_) {
        const auto& rhs = rule.GetRhs();
        if (rhs.size() == 1 && IsTerminal(rhs[0])) {
            new_rules.push_back(rule);
            continue;
        } 
        if (rhs.size() >= 2) {
            std::vector<Token> new_rhs;
            for (const auto& token : rhs) {
                if (IsTerminal(token)) {
                    Terminal term = std::get<Terminal>(token);
                    if (terminal_map.find(term) == terminal_map.end()) {
                        NonTerminal new_nt = GenerateNewNonTerminal();
                        terminal_map[term] = new_nt;
                        new_rules.emplace_back(std::vector<Token>{new_nt}, std::vector<Token>{term});
                        new_rhs.push_back(new_nt);
                        continue;
                    }
                    new_rhs.push_back(terminal_map.find(term)->second);
                    continue;
                }
                new_rhs.push_back(token);
            }
            new_rules.emplace_back(rule.GetLhs(), new_rhs);
            continue;
        }

        new_rules.push_back(rule);
    }
    rules_ = std::move(new_rules);
}

void ContextFreeGrammar::DeleteLongRules() {
    std::unordered_map<std::string, NonTerminal> tail_to_nonterminal;
    std::vector<Rule> new_rules;

    for (const auto& rule : rules_) {
        const auto& rhs = rule.GetRhs();
        if (rhs.size() <= 2) {
            new_rules.push_back(rule);
            continue;
        }

        std::vector<Token> current_rhs(rhs);
        NonTerminal current_lhs = std::get<NonTerminal>(rule.GetLhs()[0]);

        while (current_rhs.size() > 2) {
            std::vector<Token> tail(current_rhs.begin() + 1, current_rhs.end());
            std::string tail_str;

            for (const auto& token : tail) {
                tail_str += TokenToString(token) + " ";
            }

            if (tail_to_nonterminal.find(tail_str) == tail_to_nonterminal.end()) {
                NonTerminal new_nt = GenerateNewNonTerminal();
                tail_to_nonterminal[tail_str] = new_nt;
                new_rules.emplace_back(std::vector<Token>{new_nt}, tail);
                current_rhs = {current_rhs[0], new_nt};
            } else {
                current_rhs = {current_rhs[0], tail_to_nonterminal.find(tail_str)->second};
            }
        }
        new_rules.emplace_back(std::vector<Token>{current_lhs}, current_rhs);
    }
    rules_ = std::move(new_rules);
}

void ContextFreeGrammar::ToChomskyNormalForm() {
    DeleteNonGeneratingSymbols();
    DeleteUnreachableSymbols();

    std::unordered_set<NonTerminal> nullable = ComputeNullable();
    bool was_nullable = nullable.find(start_symbol_) != nullable.end();

    DeleteEpsilonRules();
    HandleEmptyWord(was_nullable);
    DeleteChainRules();
    std::unordered_map<Terminal, NonTerminal> terminal_map;
    DeleteNonChomskyRules(terminal_map);
    DeleteLongRules();
    
    std::unordered_set<std::string> unique_rules;
    std::vector<Rule> new_rules;

    for (const Rule& rule : rules_) {
        if (unique_rules.insert(rule.ToString()).second) {
            new_rules.push_back(rule);
        }
    }
    rules_ = std::move(new_rules);
}
