//
// Created by moamen on 11/15/26.
//

#ifndef MUGJC_AST_HPP
#define MUGJC_AST_HPP
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

#include "../types.hpp"

namespace mug::ast {

struct ASTNode;
struct LiteralNode {
    lexer::Literal value_;
};
struct RangeNode {
    std::unique_ptr<ASTNode> start_;
    std::unique_ptr<ASTNode> end_;
};
struct LambdaNode {};
struct StarNode {
    std::unique_ptr<ASTNode> child_;
};
struct PlusNode {
    std::unique_ptr<ASTNode> child_;
};
struct AlternationNode {
    std::unique_ptr<ASTNode> left_;
    std::unique_ptr<ASTNode> right_;
};
struct ConcatNode {
    std::unique_ptr<ASTNode> left_;
    std::unique_ptr<ASTNode> right_;
};

struct ASTNode {
    std::variant<LiteralNode, RangeNode, LambdaNode, StarNode, PlusNode,
                 AlternationNode, ConcatNode>
        node_;

    static ASTNode Literal(lexer::Literal value);
    static ASTNode Lambda();
    static ASTNode Star(ASTNode child);
    static ASTNode Plus(ASTNode child);
    static ASTNode Range(ASTNode start, ASTNode end);
    static ASTNode Alternation(ASTNode left, ASTNode right);
    static ASTNode Concat(ASTNode left, ASTNode right);
};

enum class ASTType {
    kKeyword,
    kRegularExpression,
    kPunctuation,
};

class AST {
public:
    AST() = default;
    ~AST() = default;

    AST(AST&&) noexcept = default;
    AST& operator=(AST&&) noexcept = default;

    AST(const AST&) = delete;
    AST& operator=(const AST&) = delete;

    AST(ASTNode node, ASTType type);

private:
    std::unique_ptr<ASTNode> root_;
    ASTType type_;
};
}  // namespace mug::ast

#endif  // MUGJC_AST_HPP
