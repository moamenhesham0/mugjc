//
// Created by moamen on 10/25/26.
//

#include <exception>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "io/io.hpp"
#include "lexer/generator/lexical_analyzer_generator.hpp"
#include "lexer/generator/lexical_rules_parser.hpp"
#include "logger/logger.hpp"
#include "parser/generator/cfg_rules_parser.hpp"
#include "parser/generator/ll1_table.hpp"
#include "parser/generator/parser.hpp"

int main(int argc, char** argv) {
    bool prepare_ll1 = false;
    std::vector<std::string> positional;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--prepare-ll1") {
            prepare_ll1 = true;
        } else if (arg.starts_with("--")) {
            std::cerr << "unknown option: " << arg << "\n";
            return 1;
        } else {
            positional.emplace_back(arg);
        }
    }

    if (positional.size() < 3 || positional.size() > 4) {
        std::cerr << "usage: mugjc [--prepare-ll1] <rules.txt> <grammar.txt> "
                     "<source-file> [outdir]\n";
        return 1;
    }
    const std::string outdir = positional.size() == 4 ? positional[3] : ".";

    const auto rules = mug::io::ReadFile(positional[0]);
    if (!rules) {
        std::cerr << "cannot open rules file\n";
        return 1;
    }
    const auto cfg_text = mug::io::ReadFile(positional[1]);
    if (!cfg_text) {
        std::cerr << "cannot open grammar file\n";
        return 1;
    }
    auto source = mug::io::ReadFile(positional[2]);
    if (!source) {
        std::cerr << "cannot open source file\n";
        return 1;
    }

    try {
        auto& logger = mug::log::Logger::Instance();
        logger.Clear();
        logger.set_echo_errors(false);

        mug::lexer::LexicalAnalyzerGenerator lexer_gen{
            mug::lexer::LexicalRulesParser(*rules)};
        mug::lexer::LexicalAnalyzer analyzer = lexer_gen.Generate();
        if (!mug::io::WriteFile(outdir + "/transition_table.txt",
                                lexer_gen.TransitionTable())) {
            std::cerr << "cannot write transition_table.txt\n";
            return 1;
        }
        mug::log::Info("lexer", "generated minimal DFA transition table");

        const mug::parser::Grammar grammar =
            mug::parser::CfgRulesParser(*cfg_text).Parse(prepare_ll1);
        mug::parser::LL1TableBuilder table_builder(grammar);
        table_builder.Build();
        mug::log::Info("parser", "built LL(1) predictive parsing table");

        const std::string table_output =
            "=== LL(1) GRAMMAR ===\n" + grammar.ToString() + "\n" +
            table_builder.FormatFirstAndFollow() + "\n" +
            table_builder.FormatParsingTable();
        if (!mug::io::WriteFile(outdir + "/parsing_table.txt", table_output)) {
            std::cerr << "cannot write parsing_table.txt\n";
            return 1;
        }

        analyzer.set_source(std::move(*source));
        const mug::parser::Parser parser(grammar, table_builder);
        const mug::parser::ParseResult result = parser.Parse(analyzer);

        if (!mug::io::WriteFile(outdir + "/derivation.txt",
                                result.FormatDerivation())) {
            std::cerr << "cannot write derivation.txt\n";
            return 1;
        }
        if (!mug::io::WriteFile(outdir + "/trace.txt", result.FormatTrace())) {
            std::cerr << "cannot write trace.txt\n";
            return 1;
        }

        std::cout << "--- Tokens ---\n";
        for (const auto& token : result.tokens) {
            std::cout << token.line << ":" << token.column << "\t" << token.type
                      << " (" << token.lexeme << ")\n";
        }
        std::cout << "\n--- Symbol table ---\n";
        for (size_t i = 0; i < analyzer.symbol_table().size(); ++i) {
            std::cout << i << "\t" << analyzer.symbol_table()[i] << "\n";
        }
        std::cout << "\n" << table_builder.FormatParsingTable();
        std::cout << "\n--- Leftmost derivation ---\n"
                  << result.FormatDerivation();
        std::cout << "\n--- Parser trace ---\n" << result.FormatTrace();

        if (logger.HasErrors()) {
            std::cerr << "\n--- Errors (" << logger.ErrorCount() << ") ---\n"
                      << logger.FormatErrors();
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
