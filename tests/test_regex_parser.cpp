#include <gtest/gtest.h>
#include <iostream>
#include <sstream>

#include "../src/nfa.hpp"

TEST(RegexParserTest, NFACreationFromString) {
  NFA nfa("ab.", true);

  EXPECT_EQ(nfa.ContainsPrefix("ab"), 2);
  EXPECT_EQ(nfa.ContainsPrefix("a"), 0);
}

TEST(RegexParserTest, ContainsPrefixFunctionality) {
  NFA nfa("a*b.", true);

  EXPECT_EQ(nfa.ContainsPrefix("ab"), 2);
  EXPECT_EQ(nfa.ContainsPrefix("aaab"), 4);
  EXPECT_EQ(nfa.ContainsPrefix("b"), 1);
  EXPECT_EQ(nfa.ContainsPrefix("c"), 0);
}

TEST(RegexParserTest, ComplexRegexPatterns) {
  NFA nfa("ab+c.", true);

  EXPECT_EQ(nfa.ContainsPrefix("ab"), 0);
  EXPECT_EQ(nfa.ContainsPrefix("ac"), 2);
  EXPECT_EQ(nfa.ContainsPrefix("a"), 0);
}

TEST(RegexParserTest, EdgeCases) {
  NFA empty_nfa("1", true);
  EXPECT_EQ(empty_nfa.ContainsPrefix(""), 0);
  EXPECT_EQ(empty_nfa.ContainsPrefix("a"), 0);

  NFA star_nfa("a*", true);
  EXPECT_EQ(star_nfa.ContainsPrefix(""), 0);
  EXPECT_EQ(star_nfa.ContainsPrefix("aaa"), 3);
}

TEST(RegexParserTest, ExceptionHandling) {
  EXPECT_THROW(NFA invalid_nfa("invalid++", true), std::runtime_error);
  EXPECT_THROW(NFA empty_nfa("", true), std::runtime_error);
}
