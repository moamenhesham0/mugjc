#include "grammar.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace mug::parser {

static std::vector<Symbol> LongestCommonPrefix(
    const std::vector<Production>& prods) {
    std::vector<const std::vector<Symbol>*> alts;
    alts.reserve(prods.size());
    for (const Production& p : prods) {
        if (!p.IsEpsilon()) {
            alts.push_back(&p.rhs);
        }
    }
    if (alts.size() < 2) {
        return {};
    }

    std::sort(alts.begin(), alts.end(),
              [](const auto* a, const auto* b) { return *a < *b; });

    const Symbol* best_begin = nullptr;
    size_t best_len = 0;
    for (size_t i = 0; i + 1 < alts.size(); ++i) {
        const auto& a = *alts[i];
        const auto& b = *alts[i + 1];
        const auto [it, unused] =
            std::mismatch(a.begin(), a.end(), b.begin(), b.end());
        const auto len = static_cast<size_t>(it - a.begin());
        if (len > best_len) {
            best_begin = a.data();
            best_len = len;
        }
    }
    return best_len > 0 ? std::vector<Symbol>(best_begin, best_begin + best_len)
                        : std::vector<Symbol>{};
}

static bool StartsWith(const std::vector<Symbol>& rhs,
                       const std::vector<Symbol>& prefix) {
    return rhs.size() >= prefix.size() &&
           std::equal(prefix.begin(), prefix.end(), rhs.begin());
}

static bool StartsWithNonTerminal(const Production& prod,
                                  const std::string& non_terminal) {
    return !prod.IsEpsilon() &&
           prod.rhs[0] == Symbol::NonTerminal(non_terminal);
}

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

std::string Grammar::NextFreshNonTerminal(const std::string& base) const {
    std::string candidate = base + std::string(kPrime);
    for (int i = 1; HasNonTerminal(candidate); ++i) {
        candidate = base + std::string(kPrime) + std::to_string(i);
    }
    return candidate;
}

bool Grammar::FactorOnce(const std::string& non_terminal) {
    const std::vector<Symbol> prefix =
        LongestCommonPrefix(productions_.at(non_terminal));
    if (prefix.empty()) {
        return false;
    }

    const std::string fresh = NextFreshNonTerminal(non_terminal);
    std::vector<Production> old = std::move(productions_.at(non_terminal));
    productions_[non_terminal].clear();

    std::vector<Symbol> head = prefix;
    head.push_back(Symbol::NonTerminal(fresh));
    AddProduction(non_terminal, std::move(head));

    for (auto& p : old) {
        if (StartsWith(p.rhs, prefix)) {
            std::vector<Symbol> tail(
                p.rhs.begin() + static_cast<std::ptrdiff_t>(prefix.size()),
                p.rhs.end());
            AddProduction(fresh, std::move(tail));
        } else {
            AddProduction(non_terminal, std::move(p.rhs));
        }
    }
    return true;
}

void Grammar::AddSuffixedProductions(const std::string& lhs,
                                     std::vector<std::vector<Symbol>> bodies,
                                     const std::string& suffix_nt) {
    for (auto& body : bodies) {
        body.push_back(Symbol::NonTerminal(suffix_nt));
        AddProduction(lhs, std::move(body));
    }
}

bool Grammar::SubstituteLeadingNonTerminal(const std::string& non_terminal,
                                           const std::string& earlier_nt) {
    const auto& current = productions_.at(non_terminal);
    const bool needs_expansion =
        std::any_of(current.begin(), current.end(), [&](const Production& p) {
            return StartsWithNonTerminal(p, earlier_nt);
        });
    if (!needs_expansion) {
        return false;
    }

    std::vector<Production> old = std::move(productions_.at(non_terminal));
    productions_[non_terminal].clear();

    for (auto& p : old) {
        if (!StartsWithNonTerminal(p, earlier_nt)) {
            AddProduction(non_terminal, std::move(p.rhs));
            continue;
        }
        for (const Production& replacement : productions_.at(earlier_nt)) {
            std::vector<Symbol> expanded = replacement.rhs;
            expanded.insert(expanded.end(), p.rhs.begin() + 1, p.rhs.end());
            AddProduction(non_terminal, std::move(expanded));
        }
    }
    return true;
}

bool Grammar::ExpandLeadingBefore(const std::string& non_terminal,
                                  size_t limit) {
    bool changed = false;
    for (size_t j = 0; j < limit; ++j) {
        if (SubstituteLeadingNonTerminal(non_terminal, nonTerminals_[j])) {
            changed = true;
        }
    }
    return changed;
}

void Grammar::ElimImmediateLeftRecursion(const std::string& non_terminal) {
    std::vector<std::vector<Symbol>> left_recursive_tails;
    std::vector<std::vector<Symbol>> base_alternatives;
    bool had_self_loop = false;

    for (const Production& p : productions_.at(non_terminal)) {
        if (!StartsWithNonTerminal(p, non_terminal)) {
            base_alternatives.push_back(p.rhs);
        } else if (p.rhs.size() > 1) {
            left_recursive_tails.emplace_back(p.rhs.begin() + 1, p.rhs.end());
        } else {
            had_self_loop = true;
        }
    }

    if (left_recursive_tails.empty() && !had_self_loop) {
        return;
    }
    if (base_alternatives.empty()) {
        throw std::invalid_argument("left-recursive non-terminal '" +
                                    non_terminal +
                                    "' has no non-left-recursive alternative");
    }

    productions_[non_terminal].clear();
    if (left_recursive_tails.empty()) {
        for (auto& alt : base_alternatives) {
            AddProduction(non_terminal, std::move(alt));
        }
        return;
    }

    const std::string fresh = NextFreshNonTerminal(non_terminal);
    AddSuffixedProductions(non_terminal, std::move(base_alternatives), fresh);
    AddSuffixedProductions(fresh, std::move(left_recursive_tails), fresh);
    AddProduction(fresh, {});
}

void Grammar::ElimLeftRecursion() {
    const size_t original_count = nonTerminals_.size();
    for (size_t i = 0; i < original_count; ++i) {
        const std::string non_terminal = nonTerminals_[i];
        while (ExpandLeadingBefore(non_terminal, i)) {
        }
        ElimImmediateLeftRecursion(non_terminal);
    }
}

void Grammar::LeftFactoring() {
    for (size_t i = 0; i < nonTerminals_.size(); ++i) {
        const std::string non_terminal = nonTerminals_[i];
        while (FactorOnce(non_terminal)) {
        }
    }
}

void Grammar::PrepareLL1() {
    ElimLeftRecursion();
    LeftFactoring();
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
