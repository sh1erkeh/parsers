#include "../src/nfa.hpp"
#include <gtest/gtest.h>

TEST(NFA_ContainsPrefix, SingleSymbol_Basic) {
  auto nfa = NFAFactory::CreateSymbolNfa('a');
  EXPECT_EQ(nfa.ContainsPrefix("a"), 1);
  EXPECT_EQ(nfa.ContainsPrefix("abc"), 1);
  EXPECT_EQ(nfa.ContainsPrefix("ba"), 0);
  EXPECT_EQ(nfa.ContainsPrefix(""), 0);
}

TEST(NFA_ContainsPrefix, EpsilonNFA) {
  auto nfa = NFAFactory::CreateEpsilonNfa();
  EXPECT_EQ(nfa.ContainsPrefix(""), 0);
  EXPECT_EQ(nfa.ContainsPrefix("x"), 0);
}

TEST(NFA_ContainsPrefix, ConcatTwoSymbols) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto ab = NFAFactory::ConcatNfas(a, b);

  EXPECT_EQ(ab.ContainsPrefix("ab"), 2);
  EXPECT_EQ(ab.ContainsPrefix("abc"), 2);
  EXPECT_EQ(ab.ContainsPrefix("a"), 0);
  EXPECT_EQ(ab.ContainsPrefix("xab"), 0);
}

TEST(NFA_ContainsPrefix, UnionSimple) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto a_or_b = NFAFactory::UnionNfas(a, b);

  EXPECT_EQ(a_or_b.ContainsPrefix("a"), 1);
  EXPECT_EQ(a_or_b.ContainsPrefix("bcd"), 1);
  EXPECT_EQ(a_or_b.ContainsPrefix("c"), 0);
  EXPECT_EQ(a_or_b.ContainsPrefix(""), 0);
}

TEST(NFA_ContainsPrefix, KleeneStar_A_ThenBreak) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto a_star = NFAFactory::KleeneStarNfa(a);

  EXPECT_EQ(a_star.ContainsPrefix(""), 0);
  EXPECT_EQ(a_star.ContainsPrefix("b"), 0);
  EXPECT_EQ(a_star.ContainsPrefix("aaa"), 3);
  EXPECT_EQ(a_star.ContainsPrefix("aaab"), 3);
}

TEST(NFA_ContainsPrefix, AFollowedByBStar) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto b_star = NFAFactory::KleeneStarNfa(b);
  auto a_bstar = NFAFactory::ConcatNfas(a, b_star);

  EXPECT_EQ(a_bstar.ContainsPrefix("a"), 1);
  EXPECT_EQ(a_bstar.ContainsPrefix("abbbxyz"), 4);
  EXPECT_EQ(a_bstar.ContainsPrefix("ba"), 0);
  EXPECT_EQ(a_bstar.ContainsPrefix(""), 0);
}

TEST(NFA_ContainsPrefix, OrWithConcat_a_or_bc) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto c = NFAFactory::CreateSymbolNfa('c');
  auto bc = NFAFactory::ConcatNfas(b, c);
  auto a_or_bc = NFAFactory::UnionNfas(a, bc);

  EXPECT_EQ(a_or_bc.ContainsPrefix("aX"), 1);
  EXPECT_EQ(a_or_bc.ContainsPrefix("bcdef"), 2);
  EXPECT_EQ(a_or_bc.ContainsPrefix("b"), 0);
  EXPECT_EQ(a_or_bc.ContainsPrefix("x"), 0);
}

TEST(NFA_ContainsPrefix, LongChain) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto c = NFAFactory::CreateSymbolNfa('c');
  auto d = NFAFactory::CreateSymbolNfa('d');
  auto e = NFAFactory::CreateSymbolNfa('e');
  auto ab = NFAFactory::ConcatNfas(a, b);
  auto abc = NFAFactory::ConcatNfas(ab, c);
  auto abcd = NFAFactory::ConcatNfas(abc, d);
  auto abcde = NFAFactory::ConcatNfas(abcd, e);

  EXPECT_EQ(abcde.ContainsPrefix("abcdef"), 5);
  EXPECT_EQ(abcde.ContainsPrefix("abcc"), 0);
  EXPECT_EQ(abcde.ContainsPrefix("xyz"), 0);
}

TEST(NFA_ContainsPrefix, NestedStars) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto ab = NFAFactory::ConcatNfas(a, b);
  auto ab_star = NFAFactory::KleeneStarNfa(ab);

  EXPECT_EQ(ab_star.ContainsPrefix(""), 0);
  EXPECT_EQ(ab_star.ContainsPrefix("ab"), 2);
  EXPECT_EQ(ab_star.ContainsPrefix("abababx"), 6);
  EXPECT_EQ(ab_star.ContainsPrefix("aba"), 2);
}

TEST(NFA_ContainsPrefix, OptionalLike_a_or_epsilon) {
  auto eps = NFAFactory::CreateEpsilonNfa();
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto opt = NFAFactory::UnionNfas(eps, a);

  EXPECT_EQ(opt.ContainsPrefix("a"), 1);
  EXPECT_EQ(opt.ContainsPrefix("x"), 0);
  EXPECT_EQ(opt.ContainsPrefix(""), 0);
}

TEST(NFA_ContainsPrefix, EarlyDeadEnd) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto c = NFAFactory::CreateSymbolNfa('c');
  auto ab = NFAFactory::ConcatNfas(a, b);
  auto abc = NFAFactory::ConcatNfas(ab, c);

  EXPECT_EQ(abc.ContainsPrefix("abxzzz"), 0);
}

TEST(NFA_ContainsPrefix, LongestAmongManyBranches) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  auto b = NFAFactory::CreateSymbolNfa('b');
  auto ab = NFAFactory::ConcatNfas(a, b);
  auto aba = NFAFactory::ConcatNfas(ab, a);
  auto head = NFAFactory::UnionNfas(NFAFactory::UnionNfas(a, ab), aba);
  auto b_star = NFAFactory::KleeneStarNfa(b);
  auto whole = NFAFactory::ConcatNfas(head, b_star);

  EXPECT_EQ(whole.ContainsPrefix("abbbb"), 5);
  EXPECT_EQ(whole.ContainsPrefix("aba"), 3);
  EXPECT_EQ(whole.ContainsPrefix("ax"), 1);
}
TEST(NFA_Detailed, CopyConstructorFirst) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b(a);

  EXPECT_EQ(b.ContainsPrefix("a"), 1);
  EXPECT_EQ(b.ContainsPrefix("b"), 0);
}

TEST(NFA_Detailed, AssignmentOperatorFirst) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b;
  b = a;

  EXPECT_EQ(b.ContainsPrefix("a"), 1);
}

TEST(NFA_Detailed, MoveOperationsFirst) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b(std::move(a));

  EXPECT_EQ(b.ContainsPrefix("a"), 1);

  NFA c;
  c = std::move(b);
  EXPECT_EQ(c.ContainsPrefix("a"), 1);
}
