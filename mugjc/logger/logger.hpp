//
// Created by moamen on 12/15/26.
//

#ifndef MUGJC_LOGGER_HPP
#define MUGJC_LOGGER_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace mug::log {

enum class Level {
    kInfo,
    kWarn,
    kError,
};

struct Entry {
    Level level = Level::kInfo;
    std::string source;
    size_t line = 0;
    size_t column = 0;
    std::string message;

    [[nodiscard]] std::string Format() const;
};

// Process-wide structured logger shared across lexer, parser, and driver.
class Logger {
public:
    static Logger& Instance();

    void Log(Level level, std::string source, std::string message,
             size_t line = 0, size_t column = 0);

    void Clear();
    void set_echo_errors(bool enabled) { echoErrors_ = enabled; }

    [[nodiscard]] bool HasErrors() const;
    [[nodiscard]] size_t ErrorCount() const;
    [[nodiscard]] const std::vector<Entry>& entries() const { return entries_; }
    [[nodiscard]] std::string FormatAll() const;
    [[nodiscard]] std::string FormatErrors() const;

private:
    Logger() = default;

    std::vector<Entry> entries_;
    bool echoErrors_ = true;
};

void Info(std::string source, std::string message, size_t line = 0,
          size_t column = 0);
void Warn(std::string source, std::string message, size_t line = 0,
          size_t column = 0);
void Error(std::string source, std::string message, size_t line = 0,
           size_t column = 0);

}  // namespace mug::log

#endif  // MUGJC_LOGGER_HPP
