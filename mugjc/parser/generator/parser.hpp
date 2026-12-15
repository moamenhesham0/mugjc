#ifndef MUGJC_PARSER_HPP
#define MUGJC_PARSER_HPP

#include <string>
#include <vector>

#include "../../lexer/generator/lexical_analyzer.hpp"
#include "../../token/token.hpp"
#include "../grammar/grammar.hpp"
#include "ll1_table.hpp"

namespace mug::parser {

struct TraceStep {
    std::string stack;
    std::string lookahead;
    std::string action;
};

struct ParseResult {
    bool accepted = false;
    std::vector<std::string> derivation;
    std::vector<TraceStep> trace;
    std::vector<std::string> errors;
    std::vector<token::Token> tokens;

    [[nodiscard]] std::string FormatDerivation() const;
    [[nodiscard]] std::string FormatTrace() const;
};

// Table-driven LL(1) predictive top-down parser with panic-mode recovery.
class Parser {
public:
    Parser(const Grammar& grammar, const LL1TableBuilder& table);

    [[nodiscard]] ParseResult Parse(lexer::LexicalAnalyzer& lexer) const;

private:
    const Grammar& grammar_;
    const LL1TableBuilder& table_;
};

}  // namespace mug::parser

#endif  // MUGJC_PARSER_HPP
