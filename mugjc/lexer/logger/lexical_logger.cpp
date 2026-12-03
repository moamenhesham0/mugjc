//
// Created by moamen on 11/15/26.
//

#include "lexical_logger.hpp"

#include <iostream>
#include <utility>

namespace mug::logger {
namespace {

void PrintDiagnostic(std::string_view level, std::size_t line,
                     std::size_t column, std::string_view source,
                     std::string_view message) {
    std::cerr << "line " << line << ':' << column << ": " << level << ": "
              << message << '\n';
    if (!source.empty()) {
        const std::size_t indent = column > 0 ? column - 1 : 0;
        std::cerr << "  " << source << '\n'
                  << "  " << std::string(indent, ' ') << "^\n";
    }
}

}  // namespace

void ReportError(const Error& error) {
    PrintDiagnostic("error", error.line, error.column, error.source,
                    error.message);
}

void ReportError(std::size_t line, std::size_t column, std::string_view source,
                 std::string_view message) {
    PrintDiagnostic("error", line, column, source, message);
}

void ReportWarning(std::size_t line, std::size_t column,
                   std::string_view source, std::string_view message) {
    PrintDiagnostic("warning", line, column, source, message);
}

void Info(std::string_view message) {
    std::cout << "info: " << message << '\n';
}

std::unexpected<Error> MakeError(std::size_t line, std::size_t column,
                                 std::string_view source, std::string message) {
    return std::unexpected(
        Error{line, column, std::string(source), std::move(message)});
}

}  // namespace mug::logger
