//
// Created by moamen on 11/4/26.
//

#ifndef MUGJC_LEXICAL_RULES_PARSER_HPP
#define MUGJC_LEXICAL_RULES_PARSER_HPP
#include <expected>
#include <fstream>
#include <optional>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../rules/lexer_rules.hpp"
#include "regex_parser.hpp"

namespace mug::lexer {
class LexicalRulesParser {
public:
    LexicalRulesParser(const std::string_view rules);

    ~LexicalRulesParser() = default;

    void set_rules(std::string_view rules);

    std::optional<mug::lexer::rule::Rule> NextRule();

private:
    std::string_view rules_;

    size_t cursor_;

    size_t line_{1};

    size_t priority_{};

    std::unordered_map<std::string, std::string> definitions_;

    RegexParser regex_parser_;

    std::queue<rule::Rule> pending_rules_;

    std::optional<rule::Rule> KeywordRule(std::string_view raw_rule);

    std::optional<rule::Rule> PunctuationRule(std::string_view raw_rule);

    bool AddDefinition(const std::string& token_class,
                       const std::string& token_body);

    std::string ReplaceDefinitionWithBody(std::string_view token_body);

    std::optional<rule::Rule> RegularStatement(std::string_view raw_rule);

    std::expected<rule::Rule, std::string> LiteralPunctuationRule(
        rule::Literal symbol);

    std::expected<rule::Rule, std::string> EscapedPunctuationRule(
        std::string_view symbol);

    std::optional<std::string> TokenClass(std::string_view raw_rule);

    bool IsValidIdentifier(std::string_view name);

    void ReportError(std::string_view source, size_t column,
                     std::string message) const;

    std::optional<rule::Rule> PopPendingRule();
};
}  // namespace mug::lexer

#endif  // MUGJC_LEXICAL_RULES_PARSER_HPP
