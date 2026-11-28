//
// Created by moamen on 11/15/26.
//

#include "lexical_logger.hpp"

#include <iostream>

namespace mug::lexer {

void LexicalLogger::Report(const ParseError& error) {
    std::cerr << "line " << error.line << ':' << error.column
              << ": error: " << error.message << '\n';
    if (!error.source.empty()) {
        const std::size_t indent = error.column > 0 ? error.column - 1 : 0;
        std::cerr << "  " << error.source << '\n'
                  << "  " << std::string(indent, ' ') << "^\n";
    }
}

}  // namespace mug::lexer
