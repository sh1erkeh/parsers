#include <iostream>
#include <string>

#include "nfa.hpp"

int main() {
  try {
    std::cout << "Input regex and pattern separated by a whitespace\n";
    std::string regex;
    std::string pattern;
    std::cin >> regex >> pattern;

    NFA nfa(regex, true);
    std::cout << nfa.ContainsPrefix(pattern) << '\n';
  } catch (std::exception &e) {
    std::cout << e.what() << '\n';
  }
}
