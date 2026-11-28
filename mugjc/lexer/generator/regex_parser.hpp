//
// Created by moamen on 11/27/26.
//

#ifndef MUGJC_REGEX_PARSER_HPP
#define MUGJC_REGEX_PARSER_HPP
#include <expected>
#include <string>
#include <string_view>

#include "mugjc/lexer/ast/ast.hpp"
#include "mugjc/lexer/logger/lexical_logger.hpp"

namespace mug::lexer {
class RegexParser {
public:
    using ParseResult = std::expected<ast::ASTNode, ParseError>;

    RegexParser() = default;
    ParseResult BuildRegexAST(std::string_view regex, size_t line);

private:
    size_t cursor_{};
    size_t line_{};
    std::string_view regex_;

    ParseResult ParseAlternation();
    ParseResult ParseConcat();
    ParseResult ParsePostfix();
    ParseResult ParseRange();
    ParseResult ParseAtom();
    ParseResult ParseEscaped();
    ParseResult ParseParenthesised();

    bool IsEnd() const;
    Literal Peek() const;
    void Advance();

    std::unexpected<ParseError> Fail(std::string message) const;
    std::unexpected<ParseError> FailAt(size_t column,
                                       std::string message) const;
};
}  // namespace mug::lexer

#endif  // MUGJC_REGEX_PARSER_HPP
