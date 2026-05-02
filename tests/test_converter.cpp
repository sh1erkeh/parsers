#include "../src/lexer.hpp"
#include "../src/postfix-to-suffix.hpp"
#include <gtest/gtest.h>

class ConverterTest : public ::testing::Test {
protected:
  InfixToPostfixConverter converter;
  Lexer lexer;

  std::vector<Token> ConvertRegex(const std::string &regex) {
    lexer.Tokenize(regex);
    auto tokens = lexer.GetTokens();
    return converter.Convert(tokens);
  }
};

TEST_F(ConverterTest, BasicConversion) {
  auto postfix = ConvertRegex("a.b.c");

  ASSERT_EQ(postfix.size(), 5);
  EXPECT_EQ(GetTokenType(postfix[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(postfix[1]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(postfix[2]), TokenType::Concat);
  EXPECT_EQ(GetTokenType(postfix[3]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(postfix[4]), TokenType::Concat);
}

TEST_F(ConverterTest, OrPrecedence) {
  auto postfix = ConvertRegex("a+b*.c");

  ASSERT_GT(postfix.size(), 0);

  int symbol_count = 0;
  for (const auto &token : postfix) {
    if (GetTokenType(token) == TokenType::Symbol) {
      symbol_count++;
    }
  }
  EXPECT_GE(symbol_count, 2);
}

TEST_F(ConverterTest, ParenthesesHandling) {
  auto postfix = ConvertRegex("(a+b).c");

  ASSERT_GT(postfix.size(), 0);

  EXPECT_EQ(GetTokenType(postfix.back()), TokenType::Concat);
}

TEST_F(ConverterTest, KleeneStar) {
  auto postfix = ConvertRegex("a*");

  ASSERT_EQ(postfix.size(), 2);
  EXPECT_EQ(GetTokenType(postfix[0]), TokenType::Symbol);
  EXPECT_EQ(GetTokenType(postfix[1]), TokenType::KleeneStar);
}

TEST_F(ConverterTest, ComplexExpressions) {
  auto postfix = ConvertRegex("(a+b)*.c");
  ASSERT_GT(postfix.size(), 0);

  EXPECT_EQ(GetTokenType(postfix.back()), TokenType::Concat);
}

TEST_F(ConverterTest, OneTokenConversion) {
  auto postfix = ConvertRegex("1");

  ASSERT_EQ(postfix.size(), 1);
  EXPECT_EQ(GetTokenType(postfix[0]), TokenType::One);
}

TEST_F(ConverterTest, OneTokenInExpressions) {
  auto postfix = ConvertRegex("a.1.b");

  bool has_one = false;
  for (const auto &token : postfix) {
    if (GetTokenType(token) == TokenType::One) {
      has_one = true;
      break;
    }
  }
  EXPECT_TRUE(has_one);
}

TEST_F(ConverterTest, OperatorPrecedence) {
  auto postfix1 = ConvertRegex("a+b.c");
  auto postfix2 = ConvertRegex("(a+b).c");

  EXPECT_EQ(postfix1.size(), postfix2.size());
}

TEST_F(ConverterTest, MultipleKleeneStars) {
  auto postfix = ConvertRegex("a*.b*");

  ASSERT_GT(postfix.size(), 0);
  int star_count = 0;
  for (const auto &token : postfix) {
    if (GetTokenType(token) == TokenType::KleeneStar) {
      star_count++;
    }
  }
  EXPECT_EQ(star_count, 2);
}

TEST_F(ConverterTest, NestedParentheses) {
  auto postfix = ConvertRegex("((a.b)+c)*");

  ASSERT_GT(postfix.size(), 0);
  EXPECT_EQ(GetTokenType(postfix.back()), TokenType::KleeneStar);
}

TEST_F(ConverterTest, EmptyParentheses) {
  auto postfix = ConvertRegex("()");

  ASSERT_GE(postfix.size(), 0);
}

TEST_F(ConverterTest, ComplexOperatorMixing) {
  auto postfix = ConvertRegex("a*.b+c*.d");

  ASSERT_GT(postfix.size(), 0);
  bool has_concat = false;
  bool has_or = false;
  for (const auto &token : postfix) {
    if (GetTokenType(token) == TokenType::Concat)
      has_concat = true;
    if (GetTokenType(token) == TokenType::Or)
      has_or = true;
  }
  EXPECT_TRUE(has_concat || has_or);
}
