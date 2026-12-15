#ifndef MUGJC_PARSER_CFG_RULES_PARSER_HPP
#define MUGJC_PARSER_CFG_RULES_PARSER_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "../grammar/grammar.hpp"

namespace mug::parser {

// Parses a CFG file in the `# LHS = RHS` format:
//   - Each production rule starts on a line beginning with `#`.
//   - Continuation lines (not starting with `#`) append to the previous rule.
//   - Terminals are enclosed in single quotes: 'id', 'if', ';'.
//   - `\L` represents epsilon (must stand alone in its alternative).
//   - `|` separates alternatives; `\` escapes reserved characters.
class CfgRulesParser {
public:
    explicit CfgRulesParser(std::string_view rules);

    void set_rules(std::string_view rules);

    // Parses the entire file into a validated Grammar.
    // When `prepare_ll1` is true, eliminates left recursion and performs left
    // factoring before returning.
    // Throws std::invalid_argument with line numbers on any syntax error.
    [[nodiscard]] Grammar Parse(bool prepare_ll1 = false) const;

private:
    struct RawRule {
        size_t line;  // 1-based line number where `#` appeared
        std::string
            text;  // rule text after `#`, with continuation lines joined
    };

    [[nodiscard]] std::vector<RawRule> CollectRawRules() const;
    static void ParseRule(const RawRule& raw, Grammar& grammar);
    static void ParseRhs(const std::string& lhs, std::string_view rhs,
                         size_t line, Grammar& grammar);

    std::string_view rules_;
};

}  // namespace mug::parser

#endif  // MUGJC_PARSER_CFG_RULES_PARSER_HPP
