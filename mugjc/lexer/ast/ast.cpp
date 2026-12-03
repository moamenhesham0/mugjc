//
// Created by moamen on 11/15/26.
//

#include "ast.hpp"

#include <utility>

namespace mug::ast {
namespace {

template <typename NodeT>
ASTNode MakeUnary(ASTNode child) {
    return ASTNode{NodeT{std::make_unique<ASTNode>(std::move(child))}};
}

template <typename NodeT>
ASTNode MakeBinary(ASTNode left, ASTNode right) {
    return ASTNode{NodeT{std::make_unique<ASTNode>(std::move(left)),
                         std::make_unique<ASTNode>(std::move(right))}};
}

}  // namespace

ASTNode ASTNode::Literal(lexer::Literal value) {
    return ASTNode{LiteralNode{value}};
}

ASTNode ASTNode::Lambda() {
    return ASTNode{LambdaNode{}};
}

ASTNode ASTNode::Star(ASTNode child) {
    return MakeUnary<StarNode>(std::move(child));
}

ASTNode ASTNode::Plus(ASTNode child) {
    return MakeUnary<PlusNode>(std::move(child));
}

ASTNode ASTNode::Range(ASTNode start, ASTNode end) {
    return MakeBinary<RangeNode>(std::move(start), std::move(end));
}

ASTNode ASTNode::Alternation(ASTNode left, ASTNode right) {
    return MakeBinary<AlternationNode>(std::move(left), std::move(right));
}

ASTNode ASTNode::Concat(ASTNode left, ASTNode right) {
    return MakeBinary<ConcatNode>(std::move(left), std::move(right));
}

AST::AST(ASTNode node, ASTType type)
    : root_(std::make_unique<ASTNode>(std::move(node))), type_(type) {}

}  // namespace mug::ast
