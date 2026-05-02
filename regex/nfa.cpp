#include "nfa.hpp"
#include <algorithm>

/**********************************************************************************
********************************* NFAFactory
***************************************
**********************************************************************************/

NFA NFAFactory::CreateSymbolNfa(char symbol) {
  NFA nfa;

  auto start_state = nfa.CreateState(false);
  auto end_state = nfa.CreateState(true);

  nfa.start_id_ = start_state->id;
  nfa.end_id_ = end_state->id;
  nfa.AddTransition(start_state->id, symbol, end_state->id);

  return nfa;
}

std::unordered_map<int, int> NFAFactory::CopyStates(const NFA &from,
                                                    NFA &into) {
  std::unordered_map<int, int> state_id_map;

  for (const auto &state : from.states_) {
    int new_id = into.CreateState(state->is_final)->id;
    state_id_map[state->id] = new_id;

    if (state->id == from.start_id_) {
      into.start_id_ = new_id;
    }
    if (state->id == from.end_id_) {
      into.end_id_ = new_id;
    }
  }

  for (const auto &state : from.states_) {
    int new_from_id = state_id_map[state->id];

    for (const auto &trans : state->transitions) {
      for (int old_to_id : trans.second) {
        int new_to_id = state_id_map[old_to_id];
        into.AddTransition(new_from_id, trans.first, new_to_id);
      }
    }
  }
  into.alphabet_.insert(from.alphabet_.begin(), from.alphabet_.end());

  return state_id_map;
}

NFA NFAFactory::CreateEpsilonNfa() {
  NFA nfa;

  auto start_state = nfa.CreateState(false);
  auto end_state = nfa.CreateState(true);

  nfa.start_id_ = start_state->id;
  nfa.end_id_ = end_state->id;
  nfa.AddTransition(start_state->id, NFA::kEpsilon, end_state->id);

  return nfa;
}

NFA NFAFactory::ConcatNfas(const NFA &first, const NFA &second) {
  NFA result;

  auto first_map = CopyStates(first, result);
  auto second_map = CopyStates(second, result);

  result.start_id_ = first_map[first.start_id_];
  result.end_id_ = second_map[second.end_id_];

  result.AddTransition(first_map[first.end_id_], NFA::kEpsilon,
                       second_map[second.start_id_]);

  result.UnmarkState(first_map[first.end_id_]);

  return result;
}

NFA NFAFactory::UnionNfas(const NFA &first, const NFA &second) {
  NFA result;

  auto new_start = result.CreateState(false);
  auto new_end = result.CreateState(true);

  auto first_map = CopyStates(first, result);
  auto second_map = CopyStates(second, result);

  result.start_id_ = new_start->id;
  result.end_id_ = new_end->id;

  result.AddTransition(new_start->id, NFA::kEpsilon,
                       first_map[first.start_id_]);
  result.AddTransition(new_start->id, NFA::kEpsilon,
                       second_map[second.start_id_]);

  result.AddTransition(first_map[first.end_id_], NFA::kEpsilon, new_end->id);
  result.AddTransition(second_map[second.end_id_], NFA::kEpsilon, new_end->id);

  result.UnmarkState(first_map[first.end_id_]);
  result.UnmarkState(second_map[second.end_id_]);

  return result;
}

NFA NFAFactory::KleeneStarNfa(const NFA &nfa) {
  NFA result;

  auto new_start = result.CreateState(false);
  auto new_end = result.CreateState(true);

  auto nfa_map = CopyStates(nfa, result);

  result.start_id_ = new_start->id;
  result.end_id_ = new_end->id;

  result.AddTransition(new_start->id, NFA::kEpsilon, nfa_map[nfa.start_id_]);
  result.AddTransition(new_start->id, NFA::kEpsilon, new_end->id);

  result.AddTransition(nfa_map[nfa.end_id_], NFA::kEpsilon,
                       nfa_map[nfa.start_id_]);
  result.AddTransition(nfa_map[nfa.end_id_], NFA::kEpsilon, new_end->id);

  result.UnmarkState(nfa_map[nfa.end_id_]);

  return result;
}

NFA NFAFactory::PostfixToNfa(const std::vector<Token> &postfix) {
  std::stack<NFA> nfa_stack;

  for (const auto &token : postfix) {
    switch (GetTokenType(token)) {
    case TokenType::Symbol: {
      auto symbol_token = GetIf<SymbolToken>(token);
      if (symbol_token) {
        nfa_stack.push(CreateSymbolNfa(symbol_token->symbol));
      }
      break;
    }
    case TokenType::One: {
      nfa_stack.push(CreateEpsilonNfa());
      break;
    }
    case TokenType::Concat: {
      if (nfa_stack.size() < 2) {
        throw std::runtime_error("Insufficient operands for concatenation");
      }
      NFA right = std::move(nfa_stack.top());
      nfa_stack.pop();
      NFA left = std::move(nfa_stack.top());
      nfa_stack.pop();
      nfa_stack.push(ConcatNfas(left, right));
      break;
    }
    case TokenType::Or: {
      if (nfa_stack.size() < 2) {
        throw std::runtime_error("Insufficient operands for union");
      }
      NFA right = std::move(nfa_stack.top());
      nfa_stack.pop();
      NFA left = std::move(nfa_stack.top());
      nfa_stack.pop();
      nfa_stack.push(UnionNfas(left, right));
      break;
    }
    case TokenType::KleeneStar: {
      if (nfa_stack.empty()) {
        throw std::runtime_error("Insufficient operand for Kleene star");
      }
      NFA nfa = std::move(nfa_stack.top());
      nfa_stack.pop();
      nfa_stack.push(KleeneStarNfa(nfa));
      break;
    }
    default:
      throw std::runtime_error("Unexpected token in postfix expression");
    }
  }

  if (nfa_stack.size() != 1) {
    throw std::runtime_error("Invalid regex expression: stack has " +
                             std::to_string(nfa_stack.size()) + " elements");
  }

  return nfa_stack.top();
}

/**********************************************************************************
************************************* NFA
******************************************
**********************************************************************************/

NFA::NFAState::NFAState(int state_id, bool final)
    : id(state_id), is_final(final) {}

NFA::NFA(NFA &&other) noexcept
    : size_(other.size_), start_id_(other.start_id_), end_id_(other.end_id_),
      alphabet_(std::move(other.alphabet_)), states_(std::move(other.states_)) {
  other.size_ = 0;
  other.start_id_ = -1;
  other.end_id_ = -1;
}

NFA::NFA(const NFA &other)
    : size_(other.size_), start_id_(other.start_id_), end_id_(other.end_id_),
      alphabet_(other.alphabet_) {
  for (const auto &state : other.states_) {
    auto new_state = std::make_unique<NFAState>(state->id, state->is_final);
    new_state->transitions = state->transitions;
    states_.push_back(std::move(new_state));
  }
}

NFA &NFA::operator=(NFA &&other) noexcept {
  if (this != &other) {
    states_.clear();
    size_ = other.size_;
    start_id_ = other.start_id_;
    end_id_ = other.end_id_;
    states_ = std::move(other.states_);
    alphabet_ = std::move(other.alphabet_);
    other.size_ = 0;
    other.start_id_ = -1;
    other.end_id_ = -1;
  }
  return *this;
}

NFA &NFA::operator=(const NFA &other) {
  if (this != &other) {
    states_.clear();
    size_ = other.size_;
    start_id_ = other.start_id_;
    end_id_ = other.end_id_;
    alphabet_ = other.alphabet_;

    for (const auto &state : other.states_) {
      auto new_state = std::make_unique<NFAState>(state->id, state->is_final);
      new_state->transitions = state->transitions;
      states_.push_back(std::move(new_state));
    }
  }
  return *this;
}

NFA::NFAState *NFA::GetState(int id) {
  for (auto &state : states_) {
    if (state->id == id) {
      return state.get();
    }
  }
  return nullptr;
}

const NFA::NFAState *NFA::GetState(int id) const {
  for (auto &state : states_) {
    if (state->id == id) {
      return state.get();
    }
  }
  return nullptr;
}

NFA::NFAState *NFA::CreateState(bool is_final) {
  auto state = std::make_unique<NFAState>(size_++, is_final);
  NFAState *ptr = state.get();
  states_.push_back(std::move(state));
  return ptr;
}

void NFA::UnmarkState(int id) {
  for (auto &state : states_) {
    if (state->id == id) {
      state->is_final = false;
      break;
    }
  }
}

void NFA::AddTransition(int from_id, char symbol, int to_id) {
  NFAState *from_state = GetState(from_id);
  if (from_state) {
    from_state->transitions[symbol].push_back(to_id);
    if (symbol != kEpsilon) {
      alphabet_.insert(symbol);
    }
  }
}

std::set<int> NFA::EpsilonClosure(const std::set<int> &states) const {
  std::set<int> closure = states;
  std::queue<int> to_process;

  for (int state_id : states) {
    to_process.push(state_id);
  }

  while (!to_process.empty()) {
    int current_id = to_process.front();
    to_process.pop();

    const NFAState *current_state = GetState(current_id);
    if (!current_state) {
      continue;
    }

    auto epsilon_trans = current_state->transitions.find(kEpsilon);
    if (epsilon_trans != current_state->transitions.end()) {
      for (int next_id : epsilon_trans->second) {
        if (closure.find(next_id) == closure.end()) {
          closure.insert(next_id);
          to_process.push(next_id);
        }
      }
    }
  }

  return closure;
}

std::set<int> NFA::FindReachableInOneStep(const std::set<int> &states,
                                          char symbol) const {
  std::set<int> result;

  for (int state_id : states) {
    const NFAState *state = GetState(state_id);
    if (!state) {
      continue;
    }

    auto transitions = state->transitions.find(symbol);
    if (transitions != state->transitions.end()) {
      for (int next_id : transitions->second) {
        result.insert(next_id);
      }
    }
  }

  return result;
}

bool NFA::ContainsFinalState(const std::set<int> &states) const {
  for (int state_id : states) {
    const NFAState *state = GetState(state_id);
    if (state && state->is_final) {
      return true;
    }
  }
  return false;
}

NFA::NFA(int start_size) : size_(start_size) {}

NFA::NFA(const std::string &regex, bool is_postfix) {
  Lexer lexer;
  lexer.Tokenize(regex);

  if (!is_postfix) {
    lexer.AddConcatenationOperators();
    InfixToPostfixConverter converter;
    auto postfix = converter.Convert(lexer.GetTokens());
    *this = NFAFactory::PostfixToNfa(postfix);
  } else {
    *this = NFAFactory::PostfixToNfa(lexer.GetTokens());
  }
}

void NFA::Print() const {
  std::cout << "Number of states: " << states_.size() << "\n";

  for (const auto &state : states_) {
    std::cout << "Id " << state->id;

    if (state->is_final) {
      std::cout << " (f)";
    }
    if (state->id == start_id_) {
      std::cout << " (s)";
    }
    std::cout << ":\n";

    if (state->transitions.empty()) {
      continue;
    }

    for (const auto &trans : state->transitions) {
      if (trans.first == kEpsilon) {
        std::cout << "  eps -> ";
      } else {
        std::cout << "  '" << trans.first << "' -> ";
      }

      for (int target_id : trans.second) {
        std::cout << target_id << " ";
      }
      std::cout << "\n";
    }
  }
}

int NFA::ContainsPrefix(const std::string &str) const {
  std::set<int> current = EpsilonClosure({start_id_});
  int longest_match = 0;

  for (size_t i = 0; i < str.length(); i++) {
    std::set<int> next =
        EpsilonClosure(FindReachableInOneStep(current, str[i]));

    if (next.empty()) {
      break;
    }

    current = next;

    if (ContainsFinalState(current)) {
      longest_match = i + 1;
    }
  }

  return longest_match;
}
