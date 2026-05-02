#pragma once

#include <string>
#include <variant>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <istream>
#include <ostream>
#include <cstdint>
#include <limits>
#include <sstream>
#include <stdexcept>

/**********************************************************************************
************************************* Token ***************************************
**********************************************************************************/

class NonTerminal {
    uint16_t value_;

public:
    NonTerminal() = default;
    explicit NonTerminal(uint16_t v) : value_(v) {}

    uint16_t GetValue() const { return value_; }
    bool operator==(const NonTerminal& other) const { return value_ == other.value_; }
};

class Terminal {
    uint16_t value_;

public:
    Terminal() = default;
    explicit Terminal(uint16_t v) : value_(v) {}

    uint16_t GetValue() const { return value_; }
    bool operator==(const Terminal& other) const { return value_ == other.value_; }
};

using Token = std::variant<NonTerminal, Terminal>;

bool IsNonTerminal(const Token& token);
bool IsTerminal(const Token& token);
uint16_t TokenToUint16t(const Token& token);
std::string TokenToString(const Token& token);

namespace std {
    template<> struct hash<NonTerminal> {
        size_t operator()(const NonTerminal& lit) const { return hash<uint16_t>()(lit.GetValue()); }
    };
    template<> struct hash<Terminal> {
        size_t operator()(const Terminal& term) const { return hash<uint16_t>()(term.GetValue()); }
    };
}

std::ostream& operator<<(std::ostream& os, const NonTerminal& lit);
std::ostream& operator<<(std::ostream& os, const Terminal& term);
std::ostream& operator<<(std::ostream& os, const Token& token);

/**********************************************************************************
************************************* Rule ****************************************
**********************************************************************************/

class Rule {
    std::vector<Token> lhs_;
    std::vector<Token> rhs_;

public:
    Rule(std::vector<Token> left, std::vector<Token> right);

    const std::vector<Token>& GetLhs() const { return lhs_; }
    const std::vector<Token>& GetRhs() const { return rhs_; }

    std::string ToString() const;
    bool IsEpsilon() const;
    bool IsChain() const;
    bool IsContextFree() const;
};

/**********************************************************************************
*********************************** Grammar ***************************************
**********************************************************************************/

class Grammar {
protected:
    std::unordered_set<NonTerminal> non_terminals_;
    std::unordered_set<Terminal> terminals_;
    std::vector<Rule> rules_;
    NonTerminal start_symbol_;

    bool Validate() const;

public:
    Grammar();
    Grammar(std::unordered_set<NonTerminal> non_terminals,
            std::unordered_set<Terminal> terminals,
            std::vector<Rule> rules,
            NonTerminal start_symbol);

    const std::unordered_set<NonTerminal>& GetNonTerminals() const { return non_terminals_; }
    const std::unordered_set<Terminal>& GetTerminals() const { return terminals_; }
    const std::vector<Rule>& GetRules() const { return rules_; }
    NonTerminal GetStartSymbol() const { return start_symbol_; }

    friend std::istream& operator>>(std::istream& is, Grammar& grammar);
};

class ContextFreeGrammar : public Grammar {
    bool Validate() const;

    NonTerminal GenerateNewNonTerminal();
    void DeleteNonGeneratingSymbols();
    void DeleteUnreachableSymbols();
    void DeleteEpsilonRules();
    void DeleteChainRules();
    void DeleteNonChomskyRules(std::unordered_map<Terminal, NonTerminal>& terminal_map);
    void DeleteLongRules();
    std::unordered_set<NonTerminal> ComputeNullable() const;
    void HandleEmptyWord(bool was_nullable);

public:
    ContextFreeGrammar();
    ContextFreeGrammar(std::unordered_set<NonTerminal> non_terminals,
                      std::unordered_set<Terminal> terminals,
                      std::vector<Rule> rules,
                      NonTerminal start_symbol);

    void ToChomskyNormalForm();
};

class AbstractContextFreeParser {
public:
    virtual void Fit(const ContextFreeGrammar& grammar) = 0;
    virtual bool Predict(const std::string& word) = 0;
    virtual ~AbstractContextFreeParser() = default;
};
