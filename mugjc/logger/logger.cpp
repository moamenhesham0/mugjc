//
// Created by moamen on 12/15/26.
//

#include "logger.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <utility>

namespace mug::log {

static const char* LevelName(Level level) {
    switch (level) {
        case Level::kInfo:
            return "INFO";
        case Level::kWarn:
            return "WARN";
        case Level::kError:
            return "ERROR";
    }
    return "INFO";
}

std::string Entry::Format() const {
    std::ostringstream out;
    out << '[' << LevelName(level) << ']';
    if (!source.empty()) {
        out << " [" << source << ']';
    }
    if (line > 0) {
        out << " (line " << line;
        if (column > 0) {
            out << ", col " << column;
        }
        out << ')';
    }
    out << ' ' << message;
    return out.str();
}

Logger& Logger::Instance() {
    static Logger instance;
    return instance;
}

void Logger::Log(Level level, std::string source, std::string message,
                 size_t line, size_t column) {
    entries_.push_back(
        Entry{level, std::move(source), line, column, std::move(message)});
    if (echoErrors_ && (level == Level::kWarn || level == Level::kError)) {
        std::cerr << entries_.back().Format() << '\n';
    }
}

void Logger::Clear() {
    entries_.clear();
}

bool Logger::HasErrors() const {
    return std::any_of(entries_.begin(), entries_.end(),
                       [](const Entry& e) { return e.level == Level::kError; });
}

size_t Logger::ErrorCount() const {
    return static_cast<size_t>(
        std::count_if(entries_.begin(), entries_.end(),
                      [](const Entry& e) { return e.level == Level::kError; }));
}

std::string Logger::FormatAll() const {
    std::ostringstream out;
    for (const Entry& e : entries_) {
        out << e.Format() << '\n';
    }
    return out.str();
}

std::string Logger::FormatErrors() const {
    std::ostringstream out;
    for (const Entry& e : entries_) {
        if (e.level == Level::kError) {
            out << e.Format() << '\n';
        }
    }
    return out.str();
}

void Info(std::string source, std::string message, size_t line, size_t column) {
    Logger::Instance().Log(Level::kInfo, std::move(source), std::move(message),
                           line, column);
}

void Warn(std::string source, std::string message, size_t line, size_t column) {
    Logger::Instance().Log(Level::kWarn, std::move(source), std::move(message),
                           line, column);
}

void Error(std::string source, std::string message, size_t line,
           size_t column) {
    Logger::Instance().Log(Level::kError, std::move(source), std::move(message),
                           line, column);
}

}  // namespace mug::log
