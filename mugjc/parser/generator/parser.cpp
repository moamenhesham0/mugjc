#include "parser.hpp"

#include <algorithm>
#include <iomanip>
#include <optional>
#include <sstream>
#include <utility>
#include <variant>

#include "../../logger/logger.hpp"

namespace mug::parser {

static std::string FormatSymbols(const std::vector<Symbol>& symbols) {
    if (symbols.empty()) {
        return std::string(kLambda);
    }
    std::ostringstream out;
    for (size_t i = 0; i < symbols.size(); ++i) {
        if (i > 0) {
            out << ' ';
        }
        out << symbols[i].name;
    }
    return out.str();
}

static std::string FormatTokenContext(const std::optional<token::Token>& token,
                                      size_t eof_line, size_t eof_col) {
    std::ostringstream out;
    if (!token) {
        out << "$ (EOF) at line " << eof_line << ", col " << eof_col;
        return out.str();
    }
    out << "'" << token->type << "'";
    if (token->lexeme != token->type) {
        out << " (lexeme '" << token->lexeme << "')";
    }
    out << " at line " << token->line << ", col " << token->column;
    return out.str();
}

static std::string FormatLookaheadCell(
    const std::optional<token::Token>& token) {
    if (!token) {
        return "$";
    }
    if (token->lexeme != token->type) {
        return token->type + " (" + token->lexeme + ")";
    }
    return token->type;
}

std::string ParseResult::FormatDerivation() const {
    std::ostringstream out;
    for (const std::string& line : derivation) {
        out << line << '\n';
    }
    return out.str();
}

std::string ParseResult::FormatTrace() const {
    size_t stack_width = std::string("STACK").size();
    size_t lookahead_width = std::string("LOOKAHEAD").size();
    for (const TraceStep& step : trace) {
        stack_width = std::max(stack_width, step.stack.size());
        lookahead_width = std::max(lookahead_width, step.lookahead.size());
    }

    std::ostringstream out;
    out << std::left << std::setw(6) << "STEP" << " | "
        << std::setw(static_cast<int>(stack_width)) << "STACK" << " | "
        << std::setw(static_cast<int>(lookahead_width)) << "LOOKAHEAD"
        << " | ACTION\n";
    out << std::string(6 + 3 + stack_width + 3 + lookahead_width + 3 + 32, '-')
        << '\n';

    for (size_t i = 0; i < trace.size(); ++i) {
        out << std::left << std::setw(6) << (i + 1) << " | "
            << std::setw(static_cast<int>(stack_width)) << trace[i].stack
            << " | " << std::setw(static_cast<int>(lookahead_width))
            << trace[i].lookahead << " | " << trace[i].action << '\n';
    }
    return out.str();
}

class ParseSession {
public:
    ParseSession(const Grammar& grammar, const LL1TableBuilder& table,
                 lexer::LexicalAnalyzer& lexer)
        : table_(table), lexer_(lexer) {
        const Symbol start = Symbol::NonTerminal(grammar.start_symbol());
        stack_ = {Symbol::EndOfInput(), start};
        sentential_ = {start};
    }

    ParseResult Run() {
        ParseResult result;
        result.derivation.push_back(FormatSymbols(sentential_));
        Advance(result);

        while (!stack_.empty() && !stack_.back().IsEndOfInput()) {
            const Symbol top = stack_.back();
            if (top.IsNonTerminal()) {
                StepNonTerminal(top, result);
            } else {
                StepTerminal(top, result);
            }
        }

        CheckTrailingInput(result);
        if (result.errors.empty()) {
            RecordTrace(result, "Accept");
        }
        result.accepted = result.errors.empty();
        return result;
    }

private:
    [[nodiscard]] Symbol LookaheadSymbol() const {
        return currentToken_ ? Symbol::Terminal(currentToken_->type)
                             : Symbol::EndOfInput();
    }

    void Advance(ParseResult& result) {
        currentToken_ = lexer_.NextToken();
        if (currentToken_) {
            result.tokens.push_back(*currentToken_);
        }
    }

    void RecordTrace(ParseResult& result, const std::string& action) const {
        result.trace.push_back({FormatSymbols(stack_),
                                FormatLookaheadCell(currentToken_), action});
    }

    void RecordError(ParseResult& result, const std::string& what,
                     const std::string& resolution) const {
        const size_t err_line =
            currentToken_ ? currentToken_->line : lexer_.line();
        const size_t err_col =
            currentToken_ ? currentToken_->column : lexer_.column();
        const std::string where =
            FormatTokenContext(currentToken_, lexer_.line(), lexer_.column());
        const std::string msg =
            "Error at " + where + ": " + what + " -> Recovery: " + resolution;
        result.errors.push_back(msg);
        RecordTrace(result, "ERROR: " + what + " at " + where +
                                " | RECOVERY: " + resolution);

        const std::string log_token =
            currentToken_ ? ("'" + currentToken_->type + "'") : "EOF ($)";
        mug::log::Error("parser",
                        log_token + ": " + what + " -> Recovery: " + resolution,
                        err_line, err_col);
    }

    void EraseLeftmostNonTerminal() {
        const auto it =
            std::find_if(sentential_.begin(), sentential_.end(),
                         [](const Symbol& sym) { return sym.IsNonTerminal(); });
        if (it != sentential_.end()) {
            sentential_.erase(it);
        }
    }

    void ApplyProduction(const Production& prod, ParseResult& result) {
        RecordTrace(result, "Expand " + prod.ToString());
        stack_.pop_back();
        for (auto it = prod.rhs.rbegin(); it != prod.rhs.rend(); ++it) {
            stack_.push_back(*it);
        }

        const auto leftmost =
            std::find_if(sentential_.begin(), sentential_.end(),
                         [](const Symbol& sym) { return sym.IsNonTerminal(); });
        if (leftmost != sentential_.end()) {
            const auto pos = sentential_.erase(leftmost);
            sentential_.insert(pos, prod.rhs.begin(), prod.rhs.end());
        }
        result.derivation.push_back(FormatSymbols(sentential_));
    }

    void StepTerminal(const Symbol& expected, ParseResult& result) {
        if (expected == LookaheadSymbol()) {
            RecordTrace(result, "Match '" + expected.name + "'");
            stack_.pop_back();
            Advance(result);
            return;
        }

        RecordError(result, "expected '" + expected.name + "'",
                    "panic-mode popped missing terminal '" + expected.name +
                        "' from stack");
        stack_.pop_back();
    }

    void StepNonTerminal(const Symbol& non_terminal, ParseResult& result) {
        const TableEntry* entry =
            table_.Lookup(non_terminal.name, LookaheadSymbol());

        if (entry == nullptr) {
            RecoverEmptyCell(non_terminal, result);
            return;
        }

        if (const auto* prod = std::get_if<Production>(entry)) {
            ApplyProduction(*prod, result);
            return;
        }

        RecordError(result,
                    "unexpected lookahead while parsing " + non_terminal.name +
                        " (hit SYNC entry)",
                    "panic-mode popped " + non_terminal.name + " from stack");
        stack_.pop_back();
        EraseLeftmostNonTerminal();
    }

    void RecoverEmptyCell(const Symbol& non_terminal, ParseResult& result) {
        if (!currentToken_) {
            RecordError(
                result,
                "unexpected end of input while parsing " + non_terminal.name,
                "panic-mode popped " + non_terminal.name + " from stack");
            stack_.pop_back();
            EraseLeftmostNonTerminal();
            return;
        }

        RecordError(result,
                    "no parsing table entry for " + non_terminal.name +
                        " on '" + currentToken_->type + "'",
                    "panic-mode skipped unexpected token '" +
                        currentToken_->type + "'");
        Advance(result);
    }

    void CheckTrailingInput(ParseResult& result) {
        while (currentToken_) {
            RecordError(result, "unexpected trailing token after program end",
                        "panic-mode skipped trailing token '" +
                            currentToken_->type + "'");
            Advance(result);
        }
    }

    const LL1TableBuilder& table_;
    lexer::LexicalAnalyzer& lexer_;
    std::vector<Symbol> stack_;
    std::vector<Symbol> sentential_;
    std::optional<token::Token> currentToken_;
};

Parser::Parser(const Grammar& grammar, const LL1TableBuilder& table)
    : grammar_(grammar), table_(table) {}

ParseResult Parser::Parse(lexer::LexicalAnalyzer& lexer) const {
    ParseSession session(grammar_, table_, lexer);
    return session.Run();
}

}  // namespace mug::parser
