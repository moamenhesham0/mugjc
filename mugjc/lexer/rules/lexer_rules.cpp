//
// Created by moamen on 11/13/26.
//

#include "lexer_rules.hpp"

#include <utility>

namespace mug::lexer::rule {
namespace {

Rule CreateRule(RuleType rule_type, std::string token_class,
                mug::ast::ASTNode root, mug::ast::ASTType ast_type,
                size_t priority) {
    return Rule{
        .type = rule_type,
        .tokenClass_ = std::move(token_class),
        .priority_ = priority,
        .ast_ = mug::ast::AST(std::move(root), ast_type),
    };
}

}  // namespace

Rule CreateRegexRule(const std::string_view token_class, mug::ast::ASTNode root,
                     size_t priority) {
    return CreateRule(RuleType::kRegularExpression, std::string(token_class),
                      std::move(root), mug::ast::ASTType::kRegularExpression,
                      priority);
}

Rule CreatePunctuationRule(const Literal punctuation_symbol,
                           mug::ast::ASTNode root, size_t priority) {
    return CreateRule(RuleType::kPunctuation,
                      std::string(1, static_cast<char>(punctuation_symbol)),
                      std::move(root), mug::ast::ASTType::kPunctuation,
                      priority);
}

Rule CreateKeywordRule(const std::string_view keyword, mug::ast::ASTNode root,
                       size_t priority) {
    return CreateRule(RuleType::kKeyword, std::string(keyword), std::move(root),
                      mug::ast::ASTType::kKeyword, priority);
}

}  // namespace mug::lexer::rule
