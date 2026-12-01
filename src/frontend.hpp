#pragma once

#include "minilang.hpp"

#include <memory>
#include <vector>

namespace mini {

enum class Kind {
    End, Identifier, Number, Int, Bool, True, False, If, Else, While, Print,
    Plus, Minus, Star, Slash, Bang, Assign, Equal, NotEqual, Less, LessEqual,
    Greater, GreaterEqual, And, Or, LeftParen, RightParen, LeftBrace,
    RightBrace, Semicolon, Comma
};

struct Token {
    Kind kind;
    std::string text;
    Position position;
};

enum class Type { Int, Bool };

struct Expr {
    Token token;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    Type type = Type::Int;
    std::string slot;
    std::size_t height = 0;  // Operators on the longest path to a leaf
};

struct Statement {
    Token token;
    Token name;
    std::unique_ptr<Expr> expression;
    std::vector<Statement> body;
    std::vector<Statement> alternative;
    std::string slot;
};

using Block = std::vector<Statement>;

Block parse(std::string_view source);
void check(Block& program);

}  // namespace mini
