#include "grammar.hpp"
#include "earley.hpp"

#include <iostream>
#include <vector>
#include <unordered_set>
#include <map>
#include <algorithm>

int main() {
    int n;
    int sigma;
    int p;
    std::cin >> n >> sigma >> p;

    std::unordered_set<NonTerminal> nt_chars;
    std::unordered_set<Terminal> t_chars;

    std::string line;
    std::cin >> line;

    for (char c : line) {
        nt_chars.insert(NonTerminal(c));
    }

    std::cin >> line;
    for (char c : line) {
        t_chars.insert(Terminal(c));
    }

    std::vector<Rule> rules;
    for (int i = 0; i < p; ++i) {
        std::string lhs_str;
        std::string arrow;
        std::string rhs_str;
        std::cin >> lhs_str >> arrow;

        std::getline(std::cin, rhs_str);

        NonTerminal lhs(lhs_str[0]);
        std::vector<Token> rhs;

        if (!rhs_str.empty()) {
            for (char c : rhs_str) {
                if (nt_chars.find(NonTerminal(c)) != nt_chars.end()) {
                    rhs.push_back(NonTerminal(c));
                } 
                if (t_chars.find(Terminal(c)) != t_chars.end()) {
                    rhs.push_back(Terminal(c));
                }
            }
        }

        rules.emplace_back(std::vector<Token>{lhs}, rhs);
    }

    char start_char;
    std::cin >> start_char;
    NonTerminal start_symbol(start_char);

    ContextFreeGrammar cfg(std::move(nt_chars), std::move(t_chars),
                           std::move(rules), std::move(start_symbol));

    Earley earley;
    earley.Fit(cfg);

    int m;
    std::cin >> m;

    for (int i = 0; i < m; ++i) {
        std::string word;
        std::cin >> word;
        std::cout << (earley.Predict(word) ? "Yes" : "No") << '\n';
    }

    return 0;
}
