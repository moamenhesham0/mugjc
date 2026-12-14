#include "grammar.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace mug::parser {

Symbol Symbol::Terminal(std::string name) {
    return {SymbolKind::kTerminal, std::move(name)};
}

Symbol Symbol::NonTerminal(std::string name) {
    return {SymbolKind::kNonTerminal, std::move(name)};
}

Symbol Symbol::Epsilon() {
    return {SymbolKind::kEpsilon, std::string(kLambda)};
}

Symbol Symbol::EndOfInput() {
    return {SymbolKind::kEndOfInput, std::string(kEndOfInput)};
}

std::string Production::ToString() const {
    std::ostringstream out;
    out << lhs << " -> ";
    if (rhs.empty()) {
        out << kLambda;
        return out.str();
    }
    for (size_t i = 0; i < rhs.size(); ++i) {
        if (i > 0) {
            out << ' ';
        }
        if (rhs[i].IsTerminal()) {
            out << '\'' << rhs[i].name << '\'';
        } else {
            out << rhs[i].name;
        }
    }
    return out.str();
}

void Grammar::RegisterNonTerminal(const std::string& name) {
    if (nonTerminalSet_.insert(name).second) {
        nonTerminals_.push_back(name);
    }
}

void Grammar::RegisterTerminal(const std::string& name) {
    if (terminalSet_.insert(name).second) {
        terminals_.push_back(name);
    }
}

void Grammar::AddProduction(std::string lhs, std::vector<Symbol> rhs) {
    if (lhs.empty()) {
        throw std::invalid_argument("production LHS cannot be empty");
    }
    for (const Symbol& sym : rhs) {
        if (sym.IsEpsilon() || sym.IsEndOfInput()) {
            throw std::invalid_argument(
                "epsilon/EOF symbols cannot appear inside a production RHS "
                "(use an empty RHS vector for epsilon)");
        }
        if (sym.IsTerminal()) {
            RegisterTerminal(sym.name);
        }
    }

    RegisterNonTerminal(lhs);
    auto& list = productions_[lhs];
    Production prod{std::move(lhs), std::move(rhs)};
    if (std::find(list.begin(), list.end(), prod) == list.end()) {
        list.push_back(std::move(prod));
    }
}

void Grammar::Validate() const {
    if (nonTerminals_.empty()) {
        throw std::invalid_argument("grammar contains no production rules");
    }
    for (const std::string& nt : nonTerminals_) {
        for (const Production& prod : productions_.at(nt)) {
            for (const Symbol& sym : prod.rhs) {
                if (sym.IsNonTerminal() && !HasNonTerminal(sym.name)) {
                    throw std::invalid_argument(
                        "undefined non-terminal '" + sym.name +
                        "' referenced in rule for '" + nt + "'");
                }
            }
        }
    }
}

const std::string& Grammar::start_symbol() const {
    if (nonTerminals_.empty()) {
        throw std::logic_error("empty grammar has no start symbol");
    }
    return nonTerminals_.front();
}

bool Grammar::HasNonTerminal(const std::string& name) const {
    return nonTerminalSet_.contains(name);
}

bool Grammar::HasTerminal(const std::string& name) const {
    return terminalSet_.contains(name);
}

const std::vector<Production>& Grammar::ProductionsOf(
    const std::string& non_terminal) const {
    const auto it = productions_.find(non_terminal);
    if (it == productions_.end()) {
        throw std::out_of_range("unknown non-terminal: " + non_terminal);
    }
    return it->second;
}

std::string Grammar::ToString() const {
    std::ostringstream out;
    for (const std::string& nt : nonTerminals_) {
        const auto& prods = productions_.at(nt);
        out << "# " << nt << " = ";
        for (size_t i = 0; i < prods.size(); ++i) {
            if (i > 0) {
                out << " | ";
            }
            if (prods[i].IsEpsilon()) {
                out << kLambda;
            } else {
                for (size_t j = 0; j < prods[i].rhs.size(); ++j) {
                    if (j > 0) {
                        out << ' ';
                    }
                    const Symbol& sym = prods[i].rhs[j];
                    if (sym.IsTerminal()) {
                        out << '\'' << sym.name << '\'';
                    } else {
                        out << sym.name;
                    }
                }
            }
        }
        out << '\n';
    }
    return out.str();
}

}  // namespace mug::parser
