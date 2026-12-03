//
// Created by moamen on 11/15/26.
//

#ifndef MUGJC_LEXICAL_LOGGER_HPP
#define MUGJC_LEXICAL_LOGGER_HPP

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

namespace mug::logger {

struct Error {
    std::size_t line;
    std::size_t column;  // 1-based offset within source
    std::string source;
    std::string message;
};

void ReportError(const Error& error);

void ReportError(std::size_t line, std::size_t column, std::string_view source,
                 std::string_view message);

void ReportWarning(std::size_t line, std::size_t column,
                   std::string_view source, std::string_view message);

void Info(std::string_view message);

std::unexpected<Error> MakeError(std::size_t line, std::size_t column,
                                 std::string_view source, std::string message);

}  // namespace mug::logger

#endif  // MUGJC_LEXICAL_LOGGER_HPP
