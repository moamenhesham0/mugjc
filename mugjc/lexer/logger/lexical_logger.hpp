//
// Created by moamen on 11/15/26.
//

#ifndef MUGJC_LEXICAL_LOGGER_HPP
#define MUGJC_LEXICAL_LOGGER_HPP

#include <cstddef>
#include <string>

namespace mug::lexer {

struct ParseError {
    std::size_t line;
    std::size_t column;  // 1-based offset within source
    std::string source;
    std::string message;
};

class LexicalLogger {
public:
    static void Report(const ParseError& error);
};

}  // namespace mug::lexer

#endif  // MUGJC_LEXICAL_LOGGER_HPP
