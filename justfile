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
