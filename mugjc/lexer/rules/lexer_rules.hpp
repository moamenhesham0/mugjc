//
// Created by moamen on 11/13/26.
//

#ifndef MUGJC_LEXER_RULES_HPP
#define MUGJC_LEXER_RULES_HPP
#include <string>
#include <string_view>

#include "../ast/ast.hpp"
#include "../types.hpp"

namespace mug::lexer::rule {

struct Rule {
    RuleType type;
    std::string tokenClass_;
    size_t priority_;
    mug::ast::AST ast_;
};

Rule CreateRegexRule(std::string_view token_class, mug::ast::ASTNode root,
                     size_t priority);

Rule CreatePunctuationRule(Literal punctuation_symbol, mug::ast::ASTNode root,
                           size_t priority);

Rule CreateKeywordRule(std::string_view keyword, mug::ast::ASTNode root,
                       size_t priority);
}  // namespace mug::lexer::rule

#endif  // MUGJC_LEXER_RULES_HPP
