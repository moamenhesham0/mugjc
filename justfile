# List available recipes
default:
    @just --list

# Configure (if needed) and build the compiler
build:
    @if [ ! -f cmake-build-debug/CMakeCache.txt ]; then cmake -B cmake-build-debug; fi
    cmake --build cmake-build-debug

# Build and run the lexer + LL(1) parser on a source file (pass flags="--prepare-ll1" for bonus)
run source="source.txt" grammar="grammar.txt" rules="rules.txt" outdir="out" flags="": build
    mkdir -p {{outdir}}
    ./cmake-build-debug/new_target {{flags}} {{rules}} {{grammar}} {{source}} {{outdir}}

# Run with automatic left-recursion elimination and left factoring enabled
bonus source="source.txt" grammar="grammar.txt" rules="rules.txt" outdir="out": build
    mkdir -p {{outdir}}
    ./cmake-build-debug/new_target --prepare-ll1 {{rules}} {{grammar}} {{source}} {{outdir}}

# Run with an inline snippet (e.g. just snippet 'int x; x = 5;')
snippet code grammar="grammar.txt" rules="rules.txt" outdir="out" flags="": build
    mkdir -p {{outdir}}
    printf '%s\n' {{quote(code)}} > {{outdir}}/snippet.txt
    ./cmake-build-debug/new_target {{flags}} {{rules}} {{grammar}} {{outdir}}/snippet.txt {{outdir}}

# Test case: Given Test Case from Phase II PDF
tc-given: build
    mkdir -p out/tc-given
    printf 'int x;\nx = 5;\nif (x > 2)\n{\n    x = 0;\n}\n' > out/tc-given/src.txt
    ./cmake-build-debug/new_target rules.txt grammar.txt out/tc-given/src.txt out/tc-given

# Test case: Phase I source.txt
tc-source: (run "source.txt" "grammar.txt" "rules.txt" "out/tc-source")

# Test case: TC1 (int x; while (x<5){x=x+1;})
tc1: (snippet "int x; while (x<5){x=x+1;}" "grammar.txt" "rules.txt" "out/tc1")

# Test case: TC2 panic-mode recovery (x int y; *  - ;)
tc2: build
    mkdir -p out/tc2
    printf 'x int y; *  - ;\n' > out/tc2/src.txt
    ./cmake-build-debug/new_target rules.txt grammar.txt out/tc2/src.txt out/tc2 || true

# Test case: Combined lexical + panic-mode error recovery
tc-errors: build
    mkdir -p out/tc-errors
    printf 'int x @\nx = 5;\nwhile (x < 10) {\n    x = x + ;\n}\n' > out/tc-errors/src.txt
    ./cmake-build-debug/new_target rules.txt grammar.txt out/tc-errors/src.txt out/tc-errors || true

# Test case: Bonus automatic left-recursion elimination & left factoring (--prepare-ll1)
tc-bonus: build
    mkdir -p out/tc-bonus
    printf '{ a b c d e f q }\n' > out/tc-bonus/rules.txt
    printf "# S = 'a' S | 'b' X\n# X = Z 'c' | Z 'd'\n# Y = Y 'e' | 'f'\n# Z = 'q'\n" > out/tc-bonus/grammar.txt
    printf 'a b q c\n' > out/tc-bonus/src.txt
    ./cmake-build-debug/new_target --prepare-ll1 out/tc-bonus/rules.txt out/tc-bonus/grammar.txt out/tc-bonus/src.txt out/tc-bonus

# Run all report test cases
tc-all: tc-given tc-source tc1 tc2 tc-errors tc-bonus

# Build the LaTeX report PDF and clean temporary TeX files
report:
    cd report && pdflatex -interaction=nonstopmode -halt-on-error report.tex > /dev/null && pdflatex -interaction=nonstopmode -halt-on-error report.tex > /dev/null && rm -f report.aux report.log report.out report.toc

# Format all C++ source and header files in the project
format:
    find mugjc -type f \( -name '*.hpp' -o -name '*.cpp' \) -exec clang-format -i {} +

# Check formatting without modifying files (useful for CI/pre-commit)
check-format:
    find mugjc -type f \( -name '*.hpp' -o -name '*.cpp' \) -exec clang-format --dry-run --Werror {} +

# Remove generated output directory and clean build artifacts
clean:
    rm -rf out
    @if [ -f cmake-build-debug/CMakeCache.txt ]; then cmake --build cmake-build-debug --target clean; fi
