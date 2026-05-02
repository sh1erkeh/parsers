#include "../src/lexer.hpp"
#include <gtest/gtest.h>

TEST(LexerTest, BasicSymbols) {
  Lexer lexer;
  lexer.Tokenize("a.b.c");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 5);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Symbol);
}

TEST(LexerTest, Operators) {
  Lexer lexer;
  lexer.Tokenize("(a+b+c)*");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 8);

  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[5]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[6]), TokenType::RBrace);
  EXPECT_EQ(GetTokenType(tokens[7]), TokenType::KleeneStar);
}

TEST(LexerTest, Parentheses) {
  Lexer lexer;
  lexer.Tokenize("(a+b+c*)*");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 9);

  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[5]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[6]), TokenType::KleeneStar);
  EXPECT_EQ(GetTokenType(tokens[7]), TokenType::RBrace);
  EXPECT_EQ(GetTokenType(tokens[8]), TokenType::KleeneStar);
}

TEST(LexerTest, Concat) {
  Lexer lexer;
  lexer.Tokenize("a(b+c)");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 6);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[5]), TokenType::RBrace);
}

TEST(LexerTest, HandlesSpaces) {
  Lexer lexer;
  lexer.Tokenize("a b  c");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 3);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
}

TEST(LexerTest, HandlesSpacesWithConcat) {
  Lexer lexer;
  lexer.Tokenize("a b  c");
  lexer.AddConcatenationOperators();
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 5);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Symbol);
}

TEST(LexerTest, ThrowsOnInvalidCharacters) {
  Lexer lexer;

  EXPECT_THROW(lexer.Tokenize("a&b"), std::runtime_error);
  EXPECT_THROW(lexer.Tokenize("a@b"), std::runtime_error);
  EXPECT_THROW(lexer.Tokenize("a#b"), std::runtime_error);
  EXPECT_THROW(lexer.Tokenize("a$b"), std::runtime_error);
}

TEST(LexerTest, HandlesOneToken) {
  Lexer lexer;
  lexer.Tokenize("1");
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 1);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::One);
}

TEST(LexerTest, HandlesOneTokenWithConcat) {
  Lexer lexer;
  lexer.Tokenize("1a1");
  lexer.AddConcatenationOperators();
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 5);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::One);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::One);
}

TEST(LexerTest, ComplexConcatScenarios) {
  Lexer lexer;

  lexer.Tokenize("a*b");
  lexer.AddConcatenationOperators();
  auto tokens1 = lexer.GetTokens();
  ASSERT_EQ(tokens1.size(), 4);
  EXPECT_EQ(GetTokenType(tokens1[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens1[1]), TokenType::KleeneStar);
  EXPECT_EQ(GetTokenType(tokens1[2]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens1[3]), TokenType::Symbol);

  lexer.Tokenize("(a)b");
  lexer.AddConcatenationOperators();
  auto tokens2 = lexer.GetTokens();
  ASSERT_EQ(tokens2.size(), 5);
  EXPECT_EQ(GetTokenType(tokens2[0]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens2[1]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens2[2]), TokenType::RBrace);
  EXPECT_EQ(GetTokenType(tokens2[3]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens2[4]), TokenType::Symbol);

  lexer.Tokenize("a(b)");
  lexer.AddConcatenationOperators();
  auto tokens3 = lexer.GetTokens();
  ASSERT_EQ(tokens3.size(), 5);
  EXPECT_EQ(GetTokenType(tokens3[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens3[1]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens3[2]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens3[3]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens3[4]), TokenType::RBrace);
}

TEST(LexerTest, EdgeCases) {
  Lexer lexer;

  lexer.Tokenize("");
  auto tokens1 = lexer.GetTokens();
  EXPECT_TRUE(tokens1.empty());

  lexer.Tokenize("   ");
  auto tokens2 = lexer.GetTokens();
  EXPECT_TRUE(tokens2.empty());

  lexer.Tokenize("a");
  lexer.AddConcatenationOperators();
  auto tokens3 = lexer.GetTokens();
  ASSERT_EQ(tokens3.size(), 1);
  EXPECT_EQ(GetTokenType(tokens3[0]), TokenType::Symbol);

  lexer.Tokenize("()*+");
  auto tokens4 = lexer.GetTokens();
  ASSERT_EQ(tokens4.size(), 4);
  EXPECT_EQ(GetTokenType(tokens4[0]), TokenType::LBrace);
  EXPECT_EQ(GetTokenType(tokens4[1]), TokenType::RBrace);
  EXPECT_EQ(GetTokenType(tokens4[2]), TokenType::KleeneStar);
  EXPECT_EQ(GetTokenType(tokens4[3]), TokenType::Or);
}

TEST(LexerTest, MixedOperatorsAndConcat) {
  Lexer lexer;
  lexer.Tokenize("a+b*c");
  lexer.AddConcatenationOperators();
  auto tokens = lexer.GetTokens();

  ASSERT_EQ(tokens.size(), 6);
  EXPECT_EQ(GetTokenType(tokens[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[1]), TokenType::Or);
  EXPECT_EQ(GetTokenType(tokens[2]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(tokens[3]), TokenType::KleeneStar);
  EXPECT_EQ(GetTokenType(tokens[4]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(tokens[5]), TokenType::Symbol);
}

TEST(LexerTest, GetTokensReturnsCopy) {
  Lexer lexer;
  lexer.Tokenize("ab");

  auto tokens1 = lexer.GetTokens();
  auto tokens2 = lexer.GetTokens();

  ASSERT_EQ(tokens1.size(), 2);
  ASSERT_EQ(tokens2.size(), 2);
  EXPECT_EQ(GetTokenType(tokens1[0]), GetTokenType(tokens2[0]));
  EXPECT_EQ(GetTokenType(tokens1[1]), GetTokenType(tokens2[1]));
}

TEST(LexerTest, SpecialCharacterHandling) {
  Lexer lexer;

  EXPECT_THROW(lexer.Tokenize("a@b"), std::runtime_error);
  EXPECT_THROW(lexer.Tokenize("a#b"), std::runtime_error);
  EXPECT_THROW(lexer.Tokenize("a$b"), std::runtime_error);
}

TEST(LexerTest, MaximumLengthRegex) {
  Lexer lexer;
  std::string long_regex = "a+b*c.d*e+f*g";
  lexer.Tokenize(long_regex);

  auto tokens = lexer.GetTokens();
  EXPECT_GT(tokens.size(), 5);
}

TEST(LexerTest, MixedCaseAlphabet) {
  Lexer lexer;
  lexer.Tokenize("aBcD");

  auto tokens = lexer.GetTokens();
  for (const auto &token : tokens) {
    if (GetTokenType(token) == TokenType::Symbol) {
      auto symbol = GetIf<SymbolToken>(token);
      EXPECT_TRUE(std::isalpha(symbol->symbol));
    }
  }
}

TEST(LexerTest, GetIfFunctionality) {
  Token symbol_token = SymbolToken('a');
  Token one_token = OneToken();
  Token op_token = OperatorToken(TokenType::Or);

  EXPECT_NE(GetIf<SymbolToken>(symbol_token), nullptr);
  EXPECT_EQ(GetIf<OneToken>(symbol_token), nullptr);

  EXPECT_NE(GetIf<OneToken>(one_token), nullptr);
  EXPECT_EQ(GetIf<SymbolToken>(one_token), nullptr);

  EXPECT_NE(GetIf<OperatorToken>(op_token), nullptr);
}
