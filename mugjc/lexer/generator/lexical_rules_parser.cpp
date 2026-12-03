//
// Created by moamen on 11/4/26.
//
#include "lexical_rules_parser.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <sstream>
#include <utility>

namespace mug::lexer {
namespace {

rule::RuleType DefineRule(const std::string_view raw_rule) {
    if (raw_rule.empty()) {
        return rule::RuleType::kUnknown;
    }

    if (raw_rule.front() == std::to_underlying(rule::Symbol::kLeftCurly)) {
        return rule::RuleType::kKeyword;
    }

    if (raw_rule.front() == std::to_underlying(rule::Symbol::kLeftSquare)) {
        return rule::RuleType::kPunctuation;
    }

    if (std::isalpha(static_cast<Literal>(raw_rule.front()))) {
        return rule::RuleType::kRegularStatement;
    }

    return rule::RuleType::kUnknown;
}

std::string RemoveWhitespace(std::string token_body) {
    std::erase_if(token_body, [](unsigned char c) { return std::isspace(c); });
    return token_body;
}

rule::RuleType RegularStatementType(std::string_view raw_rule) {
    const size_t symbol_index = raw_rule.find_first_of("=:");
    if (symbol_index == std::string_view::npos) {
        return rule::RuleType::kUnknown;
    }

    if (raw_rule[symbol_index] ==
        std::to_underlying(rule::Symbol::kRegularExpression)) {
        return rule::RuleType::kRegularExpression;
    }

    return rule::RuleType::kRegularDefinition;
}

size_t ColumnOf(std::string_view line, std::string_view token) {
    const size_t pos = line.find(token);
    return (pos == std::string_view::npos) ? 1 : pos + 1;
}

}  // namespace

LexicalRulesParser::LexicalRulesParser(const std::string_view rules)
    : rules_(rules), cursor_(0), line_(1), priority_(0) {}

void LexicalRulesParser::set_rules(std::string_view rules) {
    this->rules_ = rules;
    this->cursor_ = 0;
    this->line_ = 1;
}

std::optional<rule::Rule> LexicalRulesParser::PopPendingRule() {
    if (this->pending_rules_.empty()) {
        return std::nullopt;
    }

    auto popped_rule = std::move(this->pending_rules_.front());
    this->pending_rules_.pop();
    return popped_rule;
}

std::optional<rule::Rule> LexicalRulesParser::KeywordRule(
    const std::string_view raw_rule) {
    if (raw_rule.back() != std::to_underlying(rule::Symbol::kRightCurly)) {
        logger::ReportError(line_, raw_rule.size(), raw_rule,
                            "expected closing '}' in keyword rule");
        return std::nullopt;
    }

    auto content = raw_rule.substr(1, raw_rule.size() - 2);
    std::istringstream iss{std::string(content)};
    std::vector<std::string> keywords{std::istream_iterator<std::string>{iss},
                                      {}};

    for (auto& keyword : keywords) {
        if (!IsValidIdentifier(keyword)) {
            logger::ReportError(
                line_, ColumnOf(raw_rule, keyword), raw_rule,
                std::format("invalid keyword identifier '{}'", keyword));
            continue;
        }
        auto rule = rule::CreateKeywordRule(
            keyword, RegexParser::BuildTextAST(keyword), this->priority_++);
        this->pending_rules_.push(std::move(rule));
    }

    return PopPendingRule();
}

std::expected<rule::Rule, std::string>
LexicalRulesParser::LiteralPunctuationRule(const rule::Literal symbol) {
    if (std::isalnum(symbol)) {
        return std::unexpected(
            std::format("alphanumeric character '{}' cannot be punctuation",
                        static_cast<char>(symbol)));
    }

    if (rule::IsREOperator(symbol) ||
        symbol == std::to_underlying(rule::Symbol::kEscape)) {
        return std::unexpected(std::format(
            "reserved regex operator '{}' must be escaped with '\\'",
            static_cast<char>(symbol)));
    }

    return rule::CreatePunctuationRule(symbol, ast::ASTNode::Literal(symbol),
                                       this->priority_++);
}

std::expected<rule::Rule, std::string>
LexicalRulesParser::EscapedPunctuationRule(const std::string_view symbol) {
    if (symbol.front() != std::to_underlying(rule::Symbol::kEscape)) {
        return std::unexpected(
            std::format("invalid multi-character punctuation '{}'", symbol));
    }

    if (!(rule::IsREOperator(symbol.back()) ||
          symbol.back() == std::to_underlying(rule::Symbol::kEscape))) {
        return std::unexpected(
            std::format("invalid escape sequence '{}' in punctuation", symbol));
    }

    const auto escaped_char = static_cast<rule::Literal>(symbol.back());
    return rule::CreatePunctuationRule(
        escaped_char, ast::ASTNode::Literal(escaped_char), this->priority_++);
}

std::optional<rule::Rule> LexicalRulesParser::PunctuationRule(
    const std::string_view raw_rule) {
    if (raw_rule.back() != std::to_underlying(rule::Symbol::kRightSquare)) {
        logger::ReportError(line_, raw_rule.size(), raw_rule,
                            "expected closing ']' in punctuation rule");
        return std::nullopt;
    }

    const auto content = raw_rule.substr(1, raw_rule.size() - 2);
    std::istringstream iss{std::string(content)};
    const std::vector<std::string> symbols{
        std::istream_iterator<std::string>{iss}, {}};

    for (auto& symbol : symbols) {
        std::expected<rule::Rule, std::string> parsed =
            std::unexpected(std::string{});
        switch (symbol.size()) {
            case 1:
                parsed = LiteralPunctuationRule(
                    static_cast<rule::Literal>(symbol.front()));
                break;
            case 2:
                parsed = EscapedPunctuationRule(symbol);
                break;
            default:
                parsed = std::unexpected(
                    std::format("invalid punctuation symbol '{}'", symbol));
                break;
        }

        if (!parsed) {
            logger::ReportError(line_, ColumnOf(raw_rule, symbol), raw_rule,
                                parsed.error());
            continue;
        }
        this->pending_rules_.push(std::move(*parsed));
    }

    return PopPendingRule();
}

bool LexicalRulesParser::IsValidIdentifier(std::string_view name) {
    if (name.empty()) {
        return false;
    }

    if (!std::isalpha(static_cast<Literal>(name.front())) &&
        name.front() != '_') {
        return false;
    }

    return std::ranges::all_of(name, [](char c) {
        return std::isalnum(static_cast<Literal>(c)) || c == '_';
    });
}

std::optional<std::string> LexicalRulesParser::TokenClass(
    const std::string_view raw_rule) {
    const size_t token_class_size = raw_rule.find_first_of(":=");
    if (token_class_size == std::string_view::npos) {
        logger::ReportError(line_, 1, raw_rule,
                            "expected ':' or '=' in regular statement");
        return std::nullopt;
    }

    std::string_view token_class = raw_rule.substr(0, token_class_size);

    while (!token_class.empty() &&
           std::isspace(static_cast<Literal>(token_class.front()))) {
        token_class.remove_prefix(1);
    }
    while (!token_class.empty() &&
           std::isspace(static_cast<Literal>(token_class.back()))) {
        token_class.remove_suffix(1);
    }

    if (!IsValidIdentifier(token_class)) {
        logger::ReportError(
            line_, token_class.empty() ? 1 : ColumnOf(raw_rule, token_class),
            raw_rule, std::format("invalid identifier '{}'", token_class));
        return std::nullopt;
    }

    return std::string(token_class);
}

bool LexicalRulesParser::AddDefinition(const std::string& token_class,
                                       const std::string& token_body) {
    if (this->definitions_.contains(token_class)) {
        return false;
    }

    this->definitions_[token_class] = token_body;
    return true;
}

std::string LexicalRulesParser::ReplaceDefinitionWithBody(
    const std::string_view token_body) {
    std::string new_token_body;
    std::string definition_class;

    for (auto& c : token_body) {
        if (std::isalnum(static_cast<Literal>(c)) ||
            c == std::to_underlying(rule::Symbol::kUnderscore)) {
            definition_class += c;
            continue;
        }

        auto it = this->definitions_.find(definition_class);
        if (it == this->definitions_.end()) {
            new_token_body += definition_class + c;
        } else {
            new_token_body += "(" + it->second + ")" + c;
        }

        definition_class.clear();
    }

    auto it = this->definitions_.find(definition_class);
    if (it == this->definitions_.end()) {
        new_token_body += definition_class;
    } else {
        new_token_body += "(" + it->second + ")";
    }

    return new_token_body;
}

std::optional<rule::Rule> LexicalRulesParser::RegularStatement(
    const std::string_view raw_rule) {
    const auto token_class = TokenClass(raw_rule);

    if (!token_class) {
        return std::nullopt;
    }

    const rule::RuleType type = RegularStatementType(raw_rule);
    if (type == rule::RuleType::kUnknown) {
        logger::ReportError(line_, 1, raw_rule,
                            "expected ':' or '=' in regular statement");
        return std::nullopt;
    }

    std::string token_body =
        std::string(raw_rule.substr(raw_rule.find_first_of("=:") + 1));

    token_body = RemoveWhitespace(ReplaceDefinitionWithBody(token_body));

    auto ast = regex_parser_.BuildRegexAST(token_body, line_);
    if (!ast) {
        logger::ReportError(ast.error());
        return std::nullopt;
    }

    if (type == rule::RuleType::kRegularDefinition) {
        if (!AddDefinition(*token_class, token_body)) {
            logger::ReportError(
                line_, 1, raw_rule,
                std::format("redefinition of '{}'", *token_class));
        }
        return std::nullopt;
    }

    return rule::CreateRegexRule(*token_class, std::move(*ast),
                                 this->priority_++);
}

std::optional<rule::Rule> LexicalRulesParser::NextRule() {
    if (auto pending = PopPendingRule()) {
        return pending;
    }

    if (cursor_ >= rules_.size()) {
        return std::nullopt;
    }

    const auto start = cursor_;
    const auto end = rules_.find('\n', cursor_);
    const std::string_view raw_rule = (end == std::string_view::npos)
                                          ? rules_.substr(start)
                                          : rules_.substr(start, end - start);
    cursor_ = (end == std::string_view::npos) ? rules_.size() : end + 1;

    std::optional<rule::Rule> result;
    switch (DefineRule(raw_rule)) {
        case rule::RuleType::kPunctuation:
            result = PunctuationRule(raw_rule);
            break;

        case rule::RuleType::kKeyword:
            result = KeywordRule(raw_rule);
            break;

        case rule::RuleType::kRegularStatement:
            result = RegularStatement(raw_rule);
            break;

        default:
            if (!raw_rule.empty()) {
                logger::ReportError(line_, 1, raw_rule,
                                    "unrecognized rule syntax");
            }
            break;
    }
    ++line_;

    return result;
}

}  // namespace mug::lexer
