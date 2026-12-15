#ifndef MUGJC_PARSER_GRAMMAR_HPP
#define MUGJC_PARSER_GRAMMAR_HPP

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mug::parser {

static constexpr std::string_view kLambda = "\\L";
static constexpr std::string_view kEndOfInput = "$";
static constexpr std::string_view kPrime = "_PRIME";

enum class SymbolKind {
    kTerminal,
    kNonTerminal,
    kEpsilon,
    kEndOfInput,
};

// A single grammar symbol. Value-typed so it can be stored directly in
// sets/maps (for FIRST, FOLLOW, and the LL(1) parsing table).
struct Symbol {
    SymbolKind kind = SymbolKind::kTerminal;
    std::string name;

    static Symbol Terminal(std::string name);
    static Symbol NonTerminal(std::string name);
    static Symbol Epsilon();
    static Symbol EndOfInput();

    [[nodiscard]] bool IsTerminal() const {
        return kind == SymbolKind::kTerminal;
    }
    [[nodiscard]] bool IsNonTerminal() const {
        return kind == SymbolKind::kNonTerminal;
    }
    [[nodiscard]] bool IsEpsilon() const {
        return kind == SymbolKind::kEpsilon;
    }
    [[nodiscard]] bool IsEndOfInput() const {
        return kind == SymbolKind::kEndOfInput;
    }

    bool operator==(const Symbol&) const = default;
    auto operator<=>(const Symbol&) const = default;
};

// One alternative of a production rule: lhs -> rhs.
// An epsilon production (\L) is represented by an empty rhs vector.
struct Production {
    std::string lhs;
    std::vector<Symbol> rhs;

    [[nodiscard]] bool IsEpsilon() const { return rhs.empty(); }
    [[nodiscard]] std::string ToString() const;

    bool operator==(const Production&) const = default;
};

// Context-Free Grammar representation.
// Preserves input order for non-terminals and terminals so that the first
// non-terminal is always the start symbol and table/set output is
// deterministic.
class Grammar {
public:
    Grammar() = default;

    // Adds `lhs -> rhs`. The first non-terminal added becomes the start symbol.
    // Ignores exact duplicate productions for the same `lhs`.
    // Throws std::invalid_argument if `lhs` is empty or `rhs` contains
    // kEpsilon/kEndOfInput sentinels.
    void AddProduction(std::string lhs, std::vector<Symbol> rhs);

    // Verifies the grammar is non-empty and every non-terminal referenced in
    // any RHS has at least one defining rule. Throws std::invalid_argument if
    // not.
    void Validate() const;

    // Performs Left Recursion elimination and Left Factoring
    // to make it LL1 grammar
    void PrepareLL1();

    [[nodiscard]] bool empty() const { return nonTerminals_.empty(); }
    [[nodiscard]] const std::string& start_symbol() const;

    [[nodiscard]] const std::vector<std::string>& non_terminals() const {
        return nonTerminals_;
    }
    [[nodiscard]] const std::vector<std::string>& terminals() const {
        return terminals_;
    }

    [[nodiscard]] bool HasNonTerminal(const std::string& name) const;
    [[nodiscard]] bool HasTerminal(const std::string& name) const;

    // Throws std::out_of_range if `non_terminal` has no productions.
    [[nodiscard]] const std::vector<Production>& ProductionsOf(
        const std::string& non_terminal) const;

    [[nodiscard]] std::string ToString() const;

private:
    void RegisterNonTerminal(const std::string& name);
    void RegisterTerminal(const std::string& name);
    [[nodiscard]] std::string NextFreshNonTerminal(
        const std::string& base) const;
    void AddSuffixedProductions(const std::string& lhs,
                                std::vector<std::vector<Symbol>> bodies,
                                const std::string& suffix_nt);
    bool SubstituteLeadingNonTerminal(const std::string& non_terminal,
                                      const std::string& earlier_nt);
    bool ExpandLeadingBefore(const std::string& non_terminal, size_t limit);
    void ElimImmediateLeftRecursion(const std::string& non_terminal);
    bool FactorOnce(const std::string& non_terminal);
    void ElimLeftRecursion();
    void LeftFactoring();

    std::vector<std::string> nonTerminals_;
    std::unordered_set<std::string> nonTerminalSet_;

    std::vector<std::string> terminals_;
    std::unordered_set<std::string> terminalSet_;

    std::unordered_map<std::string, std::vector<Production>> productions_;
};

}  // namespace mug::parser

// Allows using Symbol as a key in std::unordered_set / std::unordered_map.
template <>
struct std::hash<mug::parser::Symbol> {
    size_t operator()(const mug::parser::Symbol& s) const noexcept {
        const size_t h1 = std::hash<int>{}(static_cast<int>(s.kind));
        const size_t h2 = std::hash<std::string>{}(s.name);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

#endif  // MUGJC_PARSER_GRAMMAR_HPP
