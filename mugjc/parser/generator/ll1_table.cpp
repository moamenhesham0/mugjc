#include "ll1_table.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace mug::parser {

LL1TableBuilder::LL1TableBuilder(const Grammar& grammar) : grammar_(grammar) {
    grammar_.Validate();
}

void LL1TableBuilder::Build() {
    firstSets_.clear();
    followSets_.clear();
    table_.clear();

    ComputeFirstSets();
    ComputeFollowSets();
    BuildParsingTable();
}

SymbolSet LL1TableBuilder::FirstOfSequence(
    const std::vector<Symbol>& alpha) const {
    SymbolSet result;

    if (alpha.empty()) {
        result.insert(Symbol::Epsilon());
        return result;
    }

    bool all_nullable = true;
    for (const Symbol& sym : alpha) {
        if (sym.IsTerminal() || sym.IsEndOfInput()) {
            result.insert(sym);
            all_nullable = false;
            break;
        }

        if (sym.IsEpsilon()) {
            continue;
        }

        const auto it = firstSets_.find(sym.name);
        if (it == firstSets_.end()) {
            all_nullable = false;
            break;
        }

        bool sym_nullable = false;
        for (const Symbol& f : it->second) {
            if (f.IsEpsilon()) {
                sym_nullable = true;
            } else {
                result.insert(f);
            }
        }

        if (!sym_nullable) {
            all_nullable = false;
            break;
        }
    }

    if (all_nullable) {
        result.insert(Symbol::Epsilon());
    }

    return result;
}

void LL1TableBuilder::ComputeFirstSets() {
    for (const std::string& nt : grammar_.non_terminals()) {
        firstSets_[nt] = {};
    }

    bool changed = true;
    while (changed) {
        changed = false;

        for (const std::string& nt : grammar_.non_terminals()) {
            auto& nt_first = firstSets_[nt];

            for (const Production& prod : grammar_.ProductionsOf(nt)) {
                const SymbolSet rhs_first = FirstOfSequence(prod.rhs);
                for (const Symbol& sym : rhs_first) {
                    if (nt_first.insert(sym).second) {
                        changed = true;
                    }
                }
            }
        }
    }
}

void LL1TableBuilder::ComputeFollowSets() {
    for (const std::string& nt : grammar_.non_terminals()) {
        followSets_[nt] = {};
    }

    followSets_[grammar_.start_symbol()].insert(Symbol::EndOfInput());

    bool changed = true;
    while (changed) {
        changed = false;

        for (const std::string& lhs : grammar_.non_terminals()) {
            for (const Production& prod : grammar_.ProductionsOf(lhs)) {
                const auto& rhs = prod.rhs;

                for (size_t i = 0; i < rhs.size(); ++i) {
                    if (!rhs[i].IsNonTerminal()) {
                        continue;
                    }

                    const std::string& B = rhs[i].name;
                    auto& follow_B = followSets_[B];

                    std::vector<Symbol> beta(
                        rhs.begin() + static_cast<std::ptrdiff_t>(i + 1),
                        rhs.end());
                    const SymbolSet first_beta = FirstOfSequence(beta);

                    bool beta_nullable = false;
                    for (const Symbol& sym : first_beta) {
                        if (sym.IsEpsilon()) {
                            beta_nullable = true;
                        } else if (follow_B.insert(sym).second) {
                            changed = true;
                        }
                    }

                    if (beta_nullable) {
                        for (const Symbol& sym : followSets_[lhs]) {
                            if (follow_B.insert(sym).second) {
                                changed = true;
                            }
                        }
                    }
                }
            }
        }
    }
}

void LL1TableBuilder::InsertProductionEntry(const std::string& non_terminal,
                                            const Symbol& terminal_or_eof,
                                            const Production& prod) {
    auto& row = table_[non_terminal];
    const auto existing = row.find(terminal_or_eof);
    if (existing != row.end()) {
        if (const auto* existing_prod =
                std::get_if<Production>(&existing->second)) {
            if (*existing_prod == prod) {
                return;
            }
            std::ostringstream err;
            err << "Grammar is not LL(1): conflict at M[" << non_terminal
                << ", ";
            if (terminal_or_eof.IsTerminal()) {
                err << '\'' << terminal_or_eof.name << '\'';
            } else {
                err << terminal_or_eof.name;
            }
            err << "] between (" << existing_prod->ToString() << ") and ("
                << prod.ToString() << ")";
            throw std::runtime_error(err.str());
        }
    }

    row.insert_or_assign(terminal_or_eof, TableEntry{prod});
}

void LL1TableBuilder::BuildParsingTable() {
    // Pass 1: Populate all production entries from FIRST and epsilon-FOLLOW
    // rules.
    for (const std::string& nt : grammar_.non_terminals()) {
        table_[nt] = {};

        for (const Production& prod : grammar_.ProductionsOf(nt)) {
            const SymbolSet first_alpha = FirstOfSequence(prod.rhs);

            bool derives_epsilon = false;
            for (const Symbol& sym : first_alpha) {
                if (sym.IsEpsilon()) {
                    derives_epsilon = true;
                } else {
                    InsertProductionEntry(nt, sym, prod);
                }
            }

            if (derives_epsilon) {
                for (const Symbol& follow_sym : followSets_.at(nt)) {
                    InsertProductionEntry(nt, follow_sym, prod);
                }
            }
        }
    }

    for (const std::string& nt : grammar_.non_terminals()) {
        auto& row = table_[nt];
        for (const Symbol& follow_sym : followSets_.at(nt)) {
            if (!row.contains(follow_sym)) {
                row.emplace(follow_sym, TableEntry{SyncEntry{}});
            }
        }
    }
}

const TableEntry* LL1TableBuilder::Lookup(const std::string& non_terminal,
                                          const Symbol& lookahead) const {
    const auto row_it = table_.find(non_terminal);
    if (row_it == table_.end()) {
        return nullptr;
    }
    const auto cell_it = row_it->second.find(lookahead);
    if (cell_it == row_it->second.end()) {
        return nullptr;
    }
    return &cell_it->second;
}

std::string LL1TableBuilder::FormatFirstAndFollow() const {
    auto format_set = [](const SymbolSet& set) {
        std::vector<Symbol> sorted(set.begin(), set.end());
        std::sort(sorted.begin(), sorted.end());

        std::ostringstream oss;
        oss << "{ ";
        for (size_t i = 0; i < sorted.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            if (sorted[i].IsTerminal()) {
                oss << '\'' << sorted[i].name << '\'';
            } else {
                oss << sorted[i].name;
            }
        }
        oss << " }";
        return oss.str();
    };

    std::ostringstream out;
    out << "=== FIRST SETS ===\n";
    for (const std::string& nt : grammar_.non_terminals()) {
        out << "FIRST(" << nt << ") = " << format_set(firstSets_.at(nt))
            << '\n';
    }

    out << "\n=== FOLLOW SETS ===\n";
    for (const std::string& nt : grammar_.non_terminals()) {
        out << "FOLLOW(" << nt << ") = " << format_set(followSets_.at(nt))
            << '\n';
    }
    return out.str();
}

std::string LL1TableBuilder::FormatParsingTable() const {
    std::vector<Production> ordered_prods;
    for (const std::string& nt : grammar_.non_terminals()) {
        for (const Production& prod : grammar_.ProductionsOf(nt)) {
            ordered_prods.push_back(prod);
        }
    }

    auto prod_label = [&](const Production& prod) {
        const auto it =
            std::find(ordered_prods.begin(), ordered_prods.end(), prod);
        return "P" + std::to_string(it - ordered_prods.begin() + 1);
    };

    std::vector<Symbol> columns;
    columns.reserve(grammar_.terminals().size() + 1);
    for (const std::string& t : grammar_.terminals()) {
        columns.push_back(Symbol::Terminal(t));
    }
    columns.push_back(Symbol::EndOfInput());

    auto col_header = [](const Symbol& col) {
        return col.IsTerminal() ? ("'" + col.name + "'") : col.name;
    };

    size_t row_width = std::string("NON-TERMINAL").size();
    for (const std::string& nt : grammar_.non_terminals()) {
        row_width = std::max(row_width, nt.size());
    }

    const size_t cell_min = std::max<size_t>(
        4, ("P" + std::to_string(ordered_prods.size())).size());
    std::vector<size_t> col_widths;
    col_widths.reserve(columns.size());
    for (const Symbol& col : columns) {
        col_widths.push_back(std::max(cell_min, col_header(col).size()));
    }

    std::ostringstream out;
    out << "=== PRODUCTIONS ===\n";
    for (size_t i = 0; i < ordered_prods.size(); ++i) {
        out << "  P" << (i + 1) << ": " << ordered_prods[i].ToString() << '\n';
    }

    out << "\n=== LL(1) PREDICTIVE PARSING TABLE ===\n";
    out << std::left << std::setw(static_cast<int>(row_width))
        << "NON-TERMINAL";
    for (size_t c = 0; c < columns.size(); ++c) {
        out << " | " << std::setw(static_cast<int>(col_widths[c]))
            << col_header(columns[c]);
    }
    out << '\n';

    size_t total_width = row_width;
    for (size_t w : col_widths) {
        total_width += 3 + w;
    }
    out << std::string(total_width, '-') << '\n';

    for (const std::string& nt : grammar_.non_terminals()) {
        out << std::left << std::setw(static_cast<int>(row_width)) << nt;
        const auto& row = table_.at(nt);
        for (size_t c = 0; c < columns.size(); ++c) {
            std::string cell = "-";
            if (const auto it = row.find(columns[c]); it != row.end()) {
                if (const auto* prod = std::get_if<Production>(&it->second)) {
                    cell = prod_label(*prod);
                } else {
                    cell = "sync";
                }
            }
            out << " | " << std::setw(static_cast<int>(col_widths[c])) << cell;
        }
        out << '\n';
    }
    return out.str();
}

}  // namespace mug::parser