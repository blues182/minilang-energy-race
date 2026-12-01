#include "frontend.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <initializer_list>
#include <unordered_map>
#include <utility>

namespace mini {
namespace {

bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool digit(char c) {
    return c >= '0' && c <= '9';
}

class Scanner {
public:
    explicit Scanner(std::string_view source) : source(source) {}

    std::vector<Token> scan() {
        std::vector<Token> tokens;
        while (true) {
            skipTrivia();
            const auto start = position;
            const auto offset = index;
            if (index == source.size()) {
                tokens.push_back({Kind::End, "", start});
                return tokens;
            }
            const char first = take();
            Kind kind;
            if (letter(first)) {
                while (letter(peek()) || digit(peek())) take();
                kind = keyword(source.substr(offset, index - offset));
            } else if (digit(first)) {
                while (digit(peek())) take();
                kind = Kind::Number;
            } else {
                kind = punctuation(first, start);
            }
            tokens.push_back({kind, std::string(source.substr(offset, index - offset)), start});
        }
    }

private:
    std::string_view source;
    std::size_t index = 0;
    Position position;

    char peek(std::size_t ahead = 0) const {
        return index + ahead < source.size() ? source[index + ahead] : '\0';
    }

    char take() {
        const char c = source[index++];
        if (c == '\n') {
            ++position.line;
            position.column = 1;
        } else {
            ++position.column;
        }
        return c;
    }

    bool accept(char expected) {
        if (peek() != expected) return false;
        take();
        return true;
    }

    void skipTrivia() {
        while (index < source.size()) {
            if (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n') {
                take();
            } else if (peek() == '/' && peek(1) == '/') {
                while (index < source.size() && peek() != '\n') take();
            } else if (peek() == '/' && peek(1) == '*') {
                const auto start = position;
                take();
                take();
                while (index < source.size() && !(peek() == '*' && peek(1) == '/')) take();
                if (index == source.size()) {
                    throw Diagnostic("lexical", start, "unterminated block comment");
                }
                take();
                take();
            } else {
                return;
            }
        }
    }

    static Kind keyword(std::string_view word) {
        static const std::unordered_map<std::string_view, Kind> keywords{
            {"int", Kind::Int}, {"bool", Kind::Bool}, {"true", Kind::True},
            {"false", Kind::False}, {"if", Kind::If}, {"else", Kind::Else},
            {"while", Kind::While}, {"print", Kind::Print}
        };
        const auto found = keywords.find(word);
        return found == keywords.end() ? Kind::Identifier : found->second;
    }

    Kind punctuation(char c, Position start) {
        switch (c) {
        case '+': return Kind::Plus;
        case '-': return Kind::Minus;
        case '*': return Kind::Star;
        case '/': return Kind::Slash;
        case '!': return accept('=') ? Kind::NotEqual : Kind::Bang;
        case '=': return accept('=') ? Kind::Equal : Kind::Assign;
        case '<': return accept('=') ? Kind::LessEqual : Kind::Less;
        case '>': return accept('=') ? Kind::GreaterEqual : Kind::Greater;
        case '&': if (accept('&')) return Kind::And; break;
        case '|': if (accept('|')) return Kind::Or; break;
        case '(': return Kind::LeftParen;
        case ')': return Kind::RightParen;
        case '{': return Kind::LeftBrace;
        case '}': return Kind::RightBrace;
        case ';': return Kind::Semicolon;
        case ',': return Kind::Comma;
        }
        throw Diagnostic("lexical", start, "unexpected character byte " +
                         std::to_string(static_cast<unsigned char>(c)));
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {}

    Block program() {
        Block result;
        while (current().kind != Kind::End) result.push_back(statement());
        return result;
    }

private:
    // Parsing, checking and code generation recurse, so bound the tree they walk.
    static constexpr std::size_t maxDepth = 256;

    // Counts open blocks, parenthesized operands and prefix operators.
    class Nesting {
    public:
        explicit Nesting(Parser& parser) : depth(parser.depth) {
            if (depth >= maxDepth) {
                throw Diagnostic("syntax", parser.current().position,
                                 "nesting exceeds " + std::to_string(maxDepth) + " levels");
            }
            ++depth;
        }
        ~Nesting() { --depth; }
        Nesting(const Nesting&) = delete;
        Nesting& operator=(const Nesting&) = delete;

    private:
        std::size_t& depth;
    };

    std::vector<Token> tokens;
    std::size_t index = 0;
    std::size_t depth = 0;

    const Token& current() const { return tokens[index]; }
    Token take() { return tokens[index++]; }

    bool match(Kind kind) {
        if (current().kind != kind) return false;
        take();
        return true;
    }

    Token expect(Kind kind, const std::string& expected) {
        if (current().kind == kind) return take();
        const auto& token = current();
        std::string actual = token.kind == Kind::End ? "end of file" : "'" + token.text + "'";
        throw Diagnostic("syntax", token.position, "expected " + expected + ", found " + actual);
    }

    Block block() {
        const Nesting nesting(*this);
        expect(Kind::LeftBrace, "'{'");
        Block statements;
        while (current().kind != Kind::RightBrace && current().kind != Kind::End) {
            statements.push_back(statement());
        }
        expect(Kind::RightBrace, "'}'");
        return statements;
    }

    std::unique_ptr<Expr> parenthesized() {
        expect(Kind::LeftParen, "'('");
        auto result = binary(0);
        expect(Kind::RightParen, "')'");
        return result;
    }

    Statement statement() {
        Statement result{};
        result.token = current();
        switch (result.token.kind) {
        case Kind::Int:
        case Kind::Bool:
            take();
            result.name = expect(Kind::Identifier, "a variable name");
            break;
        case Kind::Identifier:
            result.name = take();
            expect(Kind::Assign, "'='");
            result.expression = binary(0);
            break;
        case Kind::Print:
            take();
            result.expression = parenthesized();
            break;
        case Kind::If:
        case Kind::While:
            take();
            result.expression = parenthesized();
            result.body = block();
            if (result.token.kind == Kind::If && match(Kind::Else)) result.alternative = block();
            return result;
        case Kind::LeftBrace:
            result.body = block();
            return result;
        default:
            throw Diagnostic("syntax", current().position, "expected a statement");
        }
        expect(Kind::Semicolon, "';'");
        return result;
    }

    static int precedence(Kind kind) {
        switch (kind) {
        case Kind::Or: return 1;
        case Kind::And: return 2;
        case Kind::Equal:
        case Kind::NotEqual: return 3;
        case Kind::Less:
        case Kind::LessEqual:
        case Kind::Greater:
        case Kind::GreaterEqual: return 4;
        case Kind::Plus:
        case Kind::Minus: return 5;
        case Kind::Star:
        case Kind::Slash: return 6;
        default: return -1;
        }
    }

    // Operator chains grow the tree in a loop, so nesting alone does not bound it.
    static void setHeight(Expr& expr) {
        expr.height = expr.left->height + 1;
        if (expr.right) expr.height = std::max(expr.height, expr.right->height + 1);
        if (expr.height > maxDepth) {
            throw Diagnostic("syntax", expr.token.position,
                             "expression exceeds " + std::to_string(maxDepth) + " levels");
        }
    }

    std::unique_ptr<Expr> binary(int minimum) {
        auto left = unary();
        while (precedence(current().kind) >= minimum) {
            auto node = std::make_unique<Expr>();
            const int level = precedence(current().kind);
            node->token = take();
            node->left = std::move(left);
            node->right = binary(level + 1);
            setHeight(*node);
            left = std::move(node);
        }
        return left;
    }

    std::unique_ptr<Expr> unary() {
        if (current().kind == Kind::LeftParen) {
            const Nesting nesting(*this);
            return parenthesized();
        }
        auto node = std::make_unique<Expr>();
        node->token = current();
        switch (current().kind) {
        case Kind::Bang:
        case Kind::Minus: {
            const Nesting nesting(*this);
            take();
            node->left = unary();
            setHeight(*node);
            break;
        }
        case Kind::Identifier:
        case Kind::Number:
        case Kind::True:
        case Kind::False:
            take();
            break;
        default:
            throw Diagnostic("syntax", current().position, "expected an expression");
        }
        return node;
    }
};

struct Symbol {
    Type type;
    std::string slot;
};

class Checker {
public:
    void block(Block& statements) {
        scopes.emplace_back();
        for (auto& statement : statements) checkStatement(statement);
        scopes.pop_back();
    }

private:
    std::vector<std::unordered_map<std::string, Symbol>> scopes;
    std::size_t nextSlot = 1;

    static void require(bool condition, const Token& token, const std::string& message) {
        if (!condition) throw Diagnostic("semantic", token.position, message);
    }

    const Symbol& resolve(const Token& token) const {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            const auto found = scope->find(token.text);
            if (found != scope->end()) return found->second;
        }
        throw Diagnostic("semantic", token.position, "undeclared identifier '" + token.text + "'");
    }

    void checkStatement(Statement& statement) {
        switch (statement.token.kind) {
        case Kind::Int:
        case Kind::Bool: {
            auto& scope = scopes.back();
            const auto& name = statement.name;
            require(scope.count(name.text) == 0, name, "duplicate declaration of '" + name.text + "'");
            const Type type = statement.token.kind == Kind::Int ? Type::Int : Type::Bool;
            statement.slot = "v" + std::to_string(nextSlot++);
            scope.emplace(name.text, Symbol{type, statement.slot});
            break;
        }
        case Kind::Identifier: {
            const auto& symbol = resolve(statement.name);
            const Type actual = expression(*statement.expression);
            require(actual == symbol.type, statement.expression->token,
                    "cannot assign " + std::string(actual == Type::Int ? "int" : "bool") +
                    " to " + (symbol.type == Type::Int ? "int" : "bool") +
                    " variable '" + statement.name.text + "'");
            statement.slot = symbol.slot;
            break;
        }
        case Kind::Print:
            expression(*statement.expression);
            break;
        case Kind::If:
        case Kind::While: {
            const Type condition = expression(*statement.expression);
            require(condition == Type::Bool, statement.expression->token,
                    statement.token.text + " condition must be bool");
            block(statement.body);
            if (!statement.alternative.empty()) block(statement.alternative);
            break;
        }
        case Kind::LeftBrace:
            block(statement.body);
            break;
        default:
            throw std::logic_error("invalid statement node");
        }
    }

    Type expression(Expr& expr) {
        const auto& token = expr.token;
        switch (token.kind) {
        case Kind::Identifier: {
            const auto& symbol = resolve(token);
            expr.slot = symbol.slot;
            return expr.type = symbol.type;
        }
        case Kind::Number: {
            std::int32_t value = 0;
            const auto parsed = std::from_chars(token.text.data(), token.text.data() + token.text.size(), value);
            require(parsed.ec == std::errc{}, token, "integer literal exceeds signed 32-bit range");
            return expr.type = Type::Int;
        }
        case Kind::True:
        case Kind::False:
            return expr.type = Type::Bool;
        default:
            break;
        }

        const Type left = expression(*expr.left);
        if (!expr.right) {
            const Type required = token.kind == Kind::Bang ? Type::Bool : Type::Int;
            require(left == required, token, "invalid operand type for '" + token.text + "'");
            return expr.type = required;
        }
        const Type right = expression(*expr.right);
        switch (token.kind) {
        case Kind::And:
        case Kind::Or:
            require(left == Type::Bool && right == Type::Bool, token, "logical operands must be bool");
            return expr.type = Type::Bool;
        case Kind::Equal:
        case Kind::NotEqual:
            require(left == right, token, "equality operands must have the same type");
            return expr.type = Type::Bool;
        default:
            require(left == Type::Int && right == Type::Int, token, "operands of '" + token.text + "' must be int");
            const bool relation = token.kind == Kind::Less || token.kind == Kind::LessEqual ||
                                  token.kind == Kind::Greater || token.kind == Kind::GreaterEqual;
            return expr.type = relation ? Type::Bool : Type::Int;
        }
    }
};

}  // namespace

Block parse(std::string_view source) {
    return Parser(Scanner(source).scan()).program();
}

void check(Block& program) {
    Checker().block(program);
}

}  // namespace mini
