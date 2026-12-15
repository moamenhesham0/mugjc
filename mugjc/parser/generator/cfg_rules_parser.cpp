#include "cfg_rules_parser.hpp"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace mug::parser {
namespace {

constexpr std::string_view kBlank = " \t\r\n";

std::string_view Trim(std::string_view text) {
    const size_t first = text.find_first_not_of(kBlank);
    if (first == std::string_view::npos) {
        return {};
    }
    const size_t last = text.find_last_not_of(kBlank);
    return text.substr(first, last - first + 1);
}

// Non-terminal names must be standard identifiers (e.g. METHOD_BODY, TERM_1).
// Disallowing `'` avoids ambiguity with single-quoted terminals.
bool IsValidNonTerminal(std::string_view name) {
    if (name.empty()) {
        return false;
    }
    const auto first = static_cast<unsigned char>(name[0]);
    if (!std::isalpha(first) && first != '_') {
        return false;
    }
    for (size_t i = 1; i < name.size(); ++i) {
        const auto ch = static_cast<unsigned char>(name[i]);
        if (!std::isalnum(ch) && ch != '_') {
            return false;
        }
    }
    return true;
}

}  // namespace

CfgRulesParser::CfgRulesParser(std::string_view rules) : rules_(rules) {}

void CfgRulesParser::set_rules(std::string_view rules) {
    rules_ = rules;
}

std::vector<CfgRulesParser::RawRule> CfgRulesParser::CollectRawRules() const {
    std::vector<RawRule> raw_rules;
    size_t cursor = 0;
    size_t line_no = 0;

    while (cursor < rules_.size()) {
        size_t end = rules_.find('\n', cursor);
        if (end == std::string_view::npos) {
            end = rules_.size();
        }
        ++line_no;
        const std::string_view line = Trim(rules_.substr(cursor, end - cursor));
        cursor = (end < rules_.size()) ? end + 1 : rules_.size();

        if (line.empty()) {
            continue;
        }

        if (line.front() == '#') {
            raw_rules.push_back({line_no, std::string(Trim(line.substr(1)))});
        } else {
            if (raw_rules.empty()) {
                throw std::invalid_argument(
                    "line " + std::to_string(line_no) +
                    ": expected '#' to start the first production rule");
            }
            raw_rules.back().text.push_back(' ');
            raw_rules.back().text.append(line);
        }
    }
    return raw_rules;
}

void CfgRulesParser::ParseRule(const RawRule& raw, Grammar& grammar) {
    const std::string_view text = raw.text;
    const size_t eq = text.find('=');
    if (eq == std::string_view::npos) {
        throw std::invalid_argument("line " + std::to_string(raw.line) +
                                    ": missing '=' in production rule");
    }

    const std::string_view lhs_view = Trim(text.substr(0, eq));
    if (!IsValidNonTerminal(lhs_view)) {
        throw std::invalid_argument("line " + std::to_string(raw.line) +
                                    ": invalid non-terminal name '" +
                                    std::string(lhs_view) + "'");
    }

    const std::string_view rhs_view = Trim(text.substr(eq + 1));
    ParseRhs(std::string(lhs_view), rhs_view, raw.line, grammar);
}

void CfgRulesParser::ParseRhs(const std::string& lhs, std::string_view rhs,
                              size_t line, Grammar& grammar) {
    std::vector<Symbol> current_rhs;
    bool saw_epsilon = false;

    auto flush_alternative = [&]() {
        if (current_rhs.empty() && !saw_epsilon) {
            throw std::invalid_argument("line " + std::to_string(line) +
                                        ": empty alternative in rule for '" +
                                        lhs + "' (use \\L for epsilon)");
        }
        grammar.AddProduction(lhs, std::move(current_rhs));
        current_rhs.clear();
        saw_epsilon = false;
    };

    auto push_symbol = [&](Symbol sym) {
        if (saw_epsilon) {
            throw std::invalid_argument(
                "line " + std::to_string(line) +
                ": \\L must stand alone in an alternative for '" + lhs + "'");
        }
        current_rhs.push_back(std::move(sym));
    };

    size_t i = 0;
    while (i < rhs.size()) {
        const unsigned char c = static_cast<unsigned char>(rhs[i]);

        if (std::isspace(c)) {
            ++i;
            continue;
        }

        // Alternative separator (only outside quotes)
        if (rhs[i] == '|') {
            flush_alternative();
            ++i;
            continue;
        }

        // Single-quoted terminal: '...'
        if (rhs[i] == '\'') {
            ++i;  // skip opening quote
            std::string value;
            bool closed = false;
            while (i < rhs.size()) {
                if (rhs[i] == '\\') {
                    if (i + 1 >= rhs.size()) {
                        throw std::invalid_argument(
                            "line " + std::to_string(line) +
                            ": dangling '\\' inside terminal in rule for '" +
                            lhs + "'");
                    }
                    value.push_back(rhs[i + 1]);
                    i += 2;
                } else if (rhs[i] == '\'') {
                    ++i;  // skip closing quote
                    closed = true;
                    break;
                } else {
                    value.push_back(rhs[i]);
                    ++i;
                }
            }
            if (!closed) {
                throw std::invalid_argument(
                    "line " + std::to_string(line) +
                    ": unterminated terminal quote in rule for '" + lhs + "'");
            }
            if (value.empty()) {
                throw std::invalid_argument(
                    "line " + std::to_string(line) +
                    ": empty terminal '' in rule for '" + lhs + "'");
            }
            push_symbol(Symbol::Terminal(std::move(value)));
            continue;
        }

        // Escape outside quotes: \L (epsilon) or \<reserved>
        if (rhs[i] == '\\') {
            if (i + 1 >= rhs.size()) {
                throw std::invalid_argument("line " + std::to_string(line) +
                                            ": dangling '\\' in rule for '" +
                                            lhs + "'");
            }
            const char next = rhs[i + 1];
            if (next == 'L') {
                const bool at_boundary =
                    (i + 2 >= rhs.size()) ||
                    std::isspace(static_cast<unsigned char>(rhs[i + 2])) ||
                    rhs[i + 2] == '|' || rhs[i + 2] == '\'';
                if (!at_boundary) {
                    throw std::invalid_argument(
                        "line " + std::to_string(line) +
                        ": unexpected characters after \\L in rule for '" +
                        lhs + "'");
                }
                if (!current_rhs.empty() || saw_epsilon) {
                    throw std::invalid_argument(
                        "line " + std::to_string(line) +
                        ": \\L must stand alone in an alternative for '" + lhs +
                        "'");
                }
                saw_epsilon = true;
                i += 2;
                continue;
            }
            push_symbol(Symbol::Terminal(std::string(1, next)));
            i += 2;
            continue;
        }

        // Unquoted identifier -> non-terminal
        if (std::isalpha(c) || rhs[i] == '_') {
            const size_t start = i;
            while (i < rhs.size() &&
                   (std::isalnum(static_cast<unsigned char>(rhs[i])) ||
                    rhs[i] == '_')) {
                ++i;
            }
            push_symbol(
                Symbol::NonTerminal(std::string(rhs.substr(start, i - start))));
            continue;
        }

        throw std::invalid_argument(
            "line " + std::to_string(line) + ": unexpected character '" +
            std::string(1, rhs[i]) + "' in rule for '" + lhs +
            "' (terminals must be enclosed in single quotes)");
    }

    flush_alternative();
}

Grammar CfgRulesParser::Parse(bool prepare_ll1) const {
    Grammar grammar;
    for (const RawRule& raw : CollectRawRules()) {
        ParseRule(raw, grammar);
    }
    grammar.Validate();
    if (prepare_ll1) {
        grammar.PrepareLL1();
    }
    return grammar;
}

}  // namespace mug::parser
