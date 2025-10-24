#include "../src/nfa.hpp"
#include <gtest/gtest.h>

class NFATest : public ::testing::Test {
protected:
  static void TestGetState(const NFA &nfa) {
    auto start = nfa.GetStart();
    auto end = nfa.GetEnd();
    EXPECT_EQ(nfa.GetState(start->id), start);
    EXPECT_EQ(nfa.GetState(end->id), end);
    EXPECT_EQ(nfa.GetState(999), nullptr);
  }

  static void TestCreateAndUnmarkState() {
    NFA nfa;
    auto state = nfa.CreateState(true);
    EXPECT_EQ(state->id, 0);
    EXPECT_TRUE(state->is_final);
    nfa.UnmarkState(state->id);
    const auto *updated_state = nfa.GetState(state->id);
    EXPECT_FALSE(updated_state->is_final);
  }

  static void TestEpsilonClosureComplex() {
    NFA nfa;
    auto s0 = nfa.CreateState(false);
    auto s1 = nfa.CreateState(false);
    auto s2 = nfa.CreateState(true);
    auto s3 = nfa.CreateState(false);

    nfa.AddTransition(s0->id, NFA::kEpsilon, s1->id);
    nfa.AddTransition(s1->id, NFA::kEpsilon, s2->id);
    nfa.AddTransition(s0->id, NFA::kEpsilon, s3->id);

    auto closure = nfa.EpsilonClosure({s0->id});
    EXPECT_EQ(closure.size(), 4);
  }

  static void TestFindReachableEdgeCases() {
    auto nfa = NFAFactory::CreateSymbolNfa('a');

    auto empty_reachable = nfa.FindReachableInOneStep({}, 'a');
    EXPECT_TRUE(empty_reachable.empty());

    auto no_transition = nfa.FindReachableInOneStep({nfa.GetStart()->id}, 'b');
    EXPECT_TRUE(no_transition.empty());
  }

  static void TestContainsFinalStateEdgeCases() {
    NFA nfa;
    auto s0 = nfa.CreateState(false);

    EXPECT_FALSE(nfa.ContainsFinalState({s0->id}));
    EXPECT_FALSE(nfa.ContainsFinalState({}));
    EXPECT_FALSE(nfa.ContainsFinalState({999}));
  }

  static void TestComplexEpsilonTransitions() {
    NFA nfa;
    auto s0 = nfa.CreateState(false);
    auto s1 = nfa.CreateState(false);
    auto s2 = nfa.CreateState(true);

    nfa.start_id_ = s0->id;
    nfa.end_id_ = s2->id;

    nfa.AddTransition(s0->id, NFA::kEpsilon, s1->id);
    nfa.AddTransition(s1->id, 'a', s2->id);
    nfa.AddTransition(s0->id, NFA::kEpsilon, s2->id);

    EXPECT_EQ(nfa.ContainsPrefix("a"), 1);
    EXPECT_EQ(nfa.ContainsPrefix(""), 0);
  }

  static void TestMultipleTransitionsSameSymbol() {
    NFA nfa;
    auto s0 = nfa.CreateState(false);
    auto s1 = nfa.CreateState(true);
    auto s2 = nfa.CreateState(true);

    nfa.start_id_ = s0->id;

    nfa.AddTransition(s0->id, 'a', s1->id);
    nfa.AddTransition(s0->id, 'a', s2->id);

    EXPECT_EQ(nfa.ContainsPrefix("a"), 1);
  }

  static void TestCopyStatesWithComplexTransitions() {
    NFA source;
    auto s0 = source.CreateState(false);
    auto s1 = source.CreateState(true);
    auto s2 = source.CreateState(false);

    source.AddTransition(s0->id, 'a', s1->id);
    source.AddTransition(s0->id, 'b', s2->id);
    source.AddTransition(s1->id, NFA::kEpsilon, s2->id);

    NFA dest;
    auto mapping = NFAFactory::CopyStates(source, dest);

    EXPECT_EQ(mapping.size(), 3);
    EXPECT_EQ(dest.GetStates().size(), 3);
  }
};

TEST_F(NFATest, GetStateMethods) {
  TestGetState(NFAFactory::CreateSymbolNfa('a'));
}

TEST_F(NFATest, CreateAndUnmarkState) { TestCreateAndUnmarkState(); }

TEST_F(NFATest, EpsilonClosureComplex) { TestEpsilonClosureComplex(); }

TEST_F(NFATest, FindReachableEdgeCases) { TestFindReachableEdgeCases(); }

TEST_F(NFATest, ContainsFinalStateEdgeCases) {
  TestContainsFinalStateEdgeCases();
}

TEST_F(NFATest, ComplexEpsilonTransitions) { TestComplexEpsilonTransitions(); }

TEST_F(NFATest, MultipleTransitionsSameSymbol) {
  TestMultipleTransitionsSameSymbol();
}

TEST_F(NFATest, CopyStatesWithComplexTransitions) {
  TestCopyStatesWithComplexTransitions();
}

TEST(NFA_Detailed, CopyConstructor) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b(a);

  EXPECT_EQ(b.ContainsPrefix("a"), 1);
  EXPECT_EQ(b.ContainsPrefix("b"), 0);
}

TEST(NFA_Detailed, AssignmentOperator) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b;
  b = a;

  EXPECT_EQ(b.ContainsPrefix("a"), 1);
}

TEST(NFA_Detailed, MoveOperations) {
  auto a = NFAFactory::CreateSymbolNfa('a');
  NFA b(std::move(a));

  EXPECT_EQ(b.ContainsPrefix("a"), 1);

  NFA c;
  c = std::move(b);
  EXPECT_EQ(c.ContainsPrefix("a"), 1);
}

TEST(NFA_Detailed, NFAFromRegexString) {
  NFA nfa("a.b", false);

  EXPECT_EQ(nfa.ContainsPrefix("ab"), 2);
  EXPECT_EQ(nfa.ContainsPrefix("a"), 0);
}

TEST(NFA_Detailed, NFAFromPostfixString) {
  NFA nfa("ab.", true);

  EXPECT_EQ(nfa.ContainsPrefix("ab"), 2);
}

TEST(NFA_Detailed, PrintMethod) {
  auto nfa = NFAFactory::CreateSymbolNfa('a');

  testing::internal::CaptureStdout();
  nfa.Print();
  std::string output = testing::internal::GetCapturedStdout();

  EXPECT_FALSE(output.empty());
}

TEST(NFA_Factory, PostfixToNFAErrorCases) {
  Lexer lexer1;
  lexer1.Tokenize("a.");
  EXPECT_THROW(NFAFactory::PostfixToNfa(lexer1.GetTokens()),
               std::runtime_error);

  Lexer lexer2;
  lexer2.Tokenize("a+");
  EXPECT_THROW(NFAFactory::PostfixToNfa(lexer2.GetTokens()),
               std::runtime_error);

  Lexer lexer3;
  lexer3.Tokenize("");
  lexer3.Tokenize("*");
  EXPECT_THROW(NFAFactory::PostfixToNfa(lexer3.GetTokens()),
               std::runtime_error);

  Lexer lexer4;
  lexer4.Tokenize("aa");
  EXPECT_THROW(NFAFactory::PostfixToNfa(lexer4.GetTokens()),
               std::runtime_error);
}

TEST(NFA_Factory, PostfixWithOneToken) {
  Lexer lexer;
  lexer.Tokenize("1");
  auto nfa = NFAFactory::PostfixToNfa(lexer.GetTokens());

  EXPECT_EQ(nfa.ContainsPrefix("a"), 0);
  EXPECT_EQ(nfa.ContainsPrefix(""), 0);
}
