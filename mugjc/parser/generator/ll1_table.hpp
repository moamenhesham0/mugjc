#ifndef MUGJC_PARSER_LL1_TABLE_HPP
#define MUGJC_PARSER_LL1_TABLE_HPP

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

#include "../grammar/grammar.hpp"

namespace mug::parser {

using SymbolSet = std::unordered_set<Symbol>;

// Marker representing a panic-mode synchronization entry ("sync") in M[A, a].
struct SyncEntry {
    bool operator==(const SyncEntry&) const = default;
};

// A non-empty cell in the LL(1) predictive parsing table.
// Absent keys in the map represent empty (error) cells.
using TableEntry = std::variant<Production, SyncEntry>;

// Maps NonTerminal -> (Terminal or EndOfInput -> TableEntry)
using ParsingTable =
    std::unordered_map<std::string, std::unordered_map<Symbol, TableEntry>>;

class LL1TableBuilder {
public:
    explicit LL1TableBuilder(const Grammar& grammar);

    // Computes FIRST sets, FOLLOW sets, and constructs the LL(1) parsing table
    // with "sync" entries populated on FOLLOW set terminals that have no
    // production. Throws std::runtime_error if the grammar is not LL(1).
    void Build();

    // Computes FIRST(alpha) for an arbitrary sequence of grammar symbols.
    [[nodiscard]] SymbolSet FirstOfSequence(
        const std::vector<Symbol>& alpha) const;

    [[nodiscard]] const std::unordered_map<std::string, SymbolSet>& first_sets()
        const {
        return firstSets_;
    }

    [[nodiscard]] const std::unordered_map<std::string, SymbolSet>&
    follow_sets() const {
        return followSets_;
    }

    [[nodiscard]] const ParsingTable& table() const { return table_; }

    // Looks up M[non_terminal, lookahead].
    // Returns nullptr if the cell is empty (error entry).
    // Otherwise returns a pointer to TableEntry (either Production or
    // SyncEntry).
    [[nodiscard]] const TableEntry* Lookup(const std::string& non_terminal,
                                           const Symbol& lookahead) const;

    // Formatting helpers for debugging and writing the required output file.
    [[nodiscard]] std::string FormatFirstAndFollow() const;
    [[nodiscard]] std::string FormatParsingTable() const;

private:
    void ComputeFirstSets();
    void ComputeFollowSets();
    void BuildParsingTable();

    void InsertProductionEntry(const std::string& non_terminal,
                               const Symbol& terminal_or_eof,
                               const Production& prod);

    const Grammar& grammar_;
    std::unordered_map<std::string, SymbolSet> firstSets_;
    std::unordered_map<std::string, SymbolSet> followSets_;
    ParsingTable table_;
};

}  // namespace mug::parser

#endif  // MUGJC_PARSER_LL1_TABLE_HPP