cmake_minimum_required(VERSION 3.16)
project(mugjc CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(new_target mugjc/mugjc.cpp
        mugjc/io/io.cpp
        mugjc/io/io.hpp
        mugjc/parser/grammar/grammar.cpp
        mugjc/parser/grammar/grammar.hpp
        mugjc/parser/generator/cfg_rules_parser.cpp
        mugjc/parser/generator/cfg_rules_parser.hpp
        mugjc/parser/generator/parser.cpp
        mugjc/parser/generator/parser.hpp
        mugjc/lexer/generator/lexical_analyzer_generator.cpp
        mugjc/lexer/generator/lexical_analyzer_generator.hpp
        mugjc/lexer/generator/lexical_rules_parser.cpp
        mugjc/lexer/generator/lexical_rules_parser.hpp
        mugjc/token/token.cpp
        mugjc/token/token.hpp
        mugjc/lexer/finite_automata/dfa.cpp
        mugjc/lexer/finite_automata/dfa.hpp
        mugjc/lexer/finite_automata/nfa.cpp
        mugjc/lexer/finite_automata/nfa.hpp
        mugjc/lexer/generator/lexical_analyzer.cpp
        mugjc/lexer/generator/lexical_analyzer.hpp
        mugjc/lexer/rules/lexer_rules.cpp
        mugjc/lexer/rules/lexer_rules.hpp
        mugjc/lexer/finite_automata/thompson.cpp
        mugjc/lexer/finite_automata/thompson.hpp
        mugjc/parser/generator/ll1_table.hpp
        mugjc/parser/generator/ll1_table.cpp
        mugjc/logger/logger.hpp
        mugjc/logger/logger.cpp
)
target_compile_features(new_target PRIVATE cxx_std_20)
