//
// Created by moamen on 11/27/26.
//

#include "regex_parser.hpp"

#include <algorithm>
#include <format>
#include <utility>

namespace mug::lexer {

bool RegexParser::IsEnd() const {
    return cursor_ >= regex_.size();
}

Literal RegexParser::Peek() const {
    return regex_.at(cursor_);
}

void RegexParser::Advance() {
    cursor_ = std::min(cursor_ + 1, regex_.size());
}

std::unexpected<ParseError> RegexParser::Fail(std::string message) const {
    return FailAt(cursor_ + 1, std::move(message));
}

std::unexpected<ParseError> RegexParser::FailAt(size_t column,
                                                std::string message) const {
    return std::unexpected(
        ParseError{line_, column, std::string(regex_), std::move(message)});
}

RegexParser::ParseResult RegexParser::BuildRegexAST(std::string_view regex,
                                                    size_t line) {
    regex_ = regex;
    line_ = line;
    cursor_ = 0;

    if (regex_.empty()) {
        return Fail("empty regular expression");
    }

    auto root = ParseAlternation();
    if (!root) {
        return root;
    }

    if (!IsEnd()) {
        return Fail(std::format("unexpected '{}' in regular expression",
                                static_cast<char>(Peek())));
    }
    return root;
}

RegexParser::ParseResult RegexParser::ParseAlternation() {
    auto left = ParseConcat();
    if (!left) {
        return left;
    }

    while (!IsEnd() && rule::IsEqREOp(Peek(), rule::REOperator::kAlternate)) {
        Advance();
        auto right = ParseConcat();
        if (!right) {
            return right;
        }
        left = ast::ASTNode::Alternation(std::move(*left), std::move(*right));
    }

    return left;
}

RegexParser::ParseResult RegexParser::ParseConcat() {
    auto left = ParsePostfix();
    if (!left) {
        return left;
    }

    while (!IsEnd() && !rule::IsEqREOp(Peek(), rule::REOperator::kAlternate) &&
           !rule::IsEqREOp(Peek(), rule::REOperator::kRightParenthesis)) {
        auto right = ParsePostfix();
        if (!right) {
            return right;
        }
        left = ast::ASTNode::Concat(std::move(*left), std::move(*right));
    }

    return left;
}

RegexParser::ParseResult RegexParser::ParsePostfix() {
    auto node = ParseRange();
    if (!node || IsEnd() || !rule::IsPostfix(Peek())) {
        return node;
    }

    const Literal reop = Peek();
    Advance();

    if (rule::IsEqREOp(reop, rule::REOperator::kStar)) {
        node = ast::ASTNode::Star(std::move(*node));
    } else {
        node = ast::ASTNode::Plus(std::move(*node));
    }

    if (!IsEnd() && rule::IsPostfix(Peek())) {
        return Fail(
            std::format("consecutive quantifier '{}' without parentheses",
                        static_cast<char>(Peek())));
    }

    return node;
}

RegexParser::ParseResult RegexParser::ParseRange() {
    auto start = ParseAtom();
    if (!start || IsEnd() ||
        !rule::IsEqREOp(Peek(), rule::REOperator::kRange)) {
        return start;
    }

    const size_t range_col = cursor_ + 1;
    Advance();

    auto end = ParseAtom();
    if (!end) {
        return end;
    }

    const auto* start_lit = std::get_if<ast::LiteralNode>(&start->node_);
    const auto* end_lit = std::get_if<ast::LiteralNode>(&end->node_);
    if (!start_lit || !end_lit) {
        return FailAt(range_col,
                      "range endpoints must be single literal characters");
    }
    if (start_lit->value_ > end_lit->value_) {
        return FailAt(range_col,
                      std::format("invalid range '{}-{}': start must be <= end",
                                  static_cast<char>(start_lit->value_),
                                  static_cast<char>(end_lit->value_)));
    }

    return ast::ASTNode::Range(std::move(*start), std::move(*end));
}

RegexParser::ParseResult RegexParser::ParseAtom() {
    if (IsEnd()) {
        return Fail("expected operand");
    }

    if (Peek() == std::to_underlying(rule::Symbol::kEscape)) {
        Advance();
        return ParseEscaped();
    }

    if (rule::IsEqREOp(Peek(), rule::REOperator::kLeftParenthesis)) {
        return ParseParenthesised();
    }

    if (rule::IsSpecialLiteral(Peek())) {
        return Fail(std::format("unexpected '{}' where operand was expected",
                                static_cast<char>(Peek())));
    }

    auto node = ast::ASTNode::Literal(Peek());
    Advance();
    return node;
}

RegexParser::ParseResult RegexParser::ParseEscaped() {
    if (IsEnd()) {
        return Fail("trailing '\\' at end of regular expression");
    }

    const Literal ch = Peek();
    if (!rule::IsSpecialLiteral(ch) && ch != Lambda) {
        return Fail(std::format("invalid escape sequence '\\{}'",
                                static_cast<char>(ch)));
    }

    Advance();
    return (ch == Lambda) ? ast::ASTNode::Lambda() : ast::ASTNode::Literal(ch);
}

RegexParser::ParseResult RegexParser::ParseParenthesised() {
    const size_t open_col = cursor_ + 1;
    Advance();

    if (IsEnd()) {
        return FailAt(open_col, "unclosed '('");
    }
    if (rule::IsEqREOp(Peek(), rule::REOperator::kRightParenthesis)) {
        return Fail("empty parentheses '()'");
    }

    auto node = ParseAlternation();
    if (!node) {
        return node;
    }

    if (IsEnd() ||
        !rule::IsEqREOp(Peek(), rule::REOperator::kRightParenthesis)) {
        return FailAt(open_col, "expected ')' to close '('");
    }

    Advance();
    return node;
}

}  // namespace mug::lexer
