#ifndef MUGJC_LEXER_TYPES_HPP
#define MUGJC_LEXER_TYPES_HPP

#include <array>
#include <concepts>
#include <cstddef>
#include <limits>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace mug::lexer {

using Literal = unsigned char;
using StateId = std::size_t;

inline constexpr StateId TrapState = std::numeric_limits<StateId>::max();
inline constexpr std::size_t AlphabetSize =
    std::numeric_limits<Literal>::max() + 1;
inline constexpr Literal Lambda = 'L';

namespace rule {

using mug::lexer::Literal;
using mug::lexer::StateId;

static constexpr unsigned char LAMBDA = 'L';

enum class Symbol {
    kRegularExpression = ':',
    kRegularDefinition = '=',
    kLeftSquare = '[',
    kRightSquare = ']',
    kLeftCurly = '{',
    kRightCurly = '}',
    kEscape = '\\',
    kUnderscore = '_',
};

enum class REOperator {
    kLeftParenthesis = '(',
    kRightParenthesis = ')',
    kPlus = '+',
    kStar = '*',
    kRange = '-',
    kAlternate = '|'
};

inline const std::unordered_set<REOperator> REOperators = {
    REOperator::kLeftParenthesis,
    REOperator::kRightParenthesis,
    REOperator::kAlternate,
    REOperator::kStar,
    REOperator::kPlus,
    REOperator::kRange};

inline bool IsEqREOp(Literal literal, REOperator op) {
    return literal == std::to_underlying(op);
}

inline bool IsPostfix(Literal literal) {
    return literal == std::to_underlying(REOperator::kPlus) ||
           literal == std::to_underlying(REOperator::kStar);
}

inline bool IsREOperator(Literal literal) {
    return REOperators.contains(static_cast<REOperator>(literal));
}

inline bool IsSpecialLiteral(Literal literal) {
    return IsREOperator(literal) ||
           literal == std::to_underlying(Symbol::kEscape) ||
           literal == std::to_underlying(Symbol::kRegularExpression) ||
           literal == std::to_underlying(Symbol::kRegularDefinition);
}

enum class RuleType {
    kRegularStatement,
    kRegularExpression,
    kRegularDefinition,
    kPunctuation,
    kKeyword,
    kUnknown,
};

}  // namespace rule
}  // namespace mug::lexer

#endif  // MUGJC_LEXER_TYPES_HPP
