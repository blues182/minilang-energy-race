#include "frontend.hpp"

#include <fstream>
#include <initializer_list>
#include <sstream>
#include <utility>

namespace mini {
namespace {

class Generator {
public:
    std::string generate(const Block& program) {
        block(program);
        return output.str();
    }

private:
    std::ostringstream output;
    std::size_t temporary = 0;
    std::size_t label = 0;

    std::string nextTemp() { return "t" + std::to_string(++temporary); }
    std::string nextLabel() { return "L" + std::to_string(++label); }

    void emit(std::string_view opcode, std::initializer_list<std::string_view> operands) {
        output << opcode;
        for (const auto operand : operands) output << ' ' << operand;
        output << '\n';
    }

    void block(const Block& statements) {
        for (const auto& statement : statements) generateStatement(statement);
    }

    void generateStatement(const Statement& statement) {
        switch (statement.token.kind) {
        case Kind::Int:
        case Kind::Bool:
            emit("mov", {statement.slot, statement.token.kind == Kind::Int ? "0" : "false"});
            break;
        case Kind::Identifier:
            emit("mov", {statement.slot, expression(*statement.expression)});
            break;
        case Kind::Print:
            emit("print", {expression(*statement.expression)});
            break;
        case Kind::If: {
            const auto alternative = nextLabel();
            const auto condition = expression(*statement.expression);
            emit("jz", {condition, alternative});
            block(statement.body);
            if (statement.alternative.empty()) {
                emit("label", {alternative});
                break;
            }
            const auto end = nextLabel();
            emit("jmp", {end});
            emit("label", {alternative});
            block(statement.alternative);
            emit("label", {end});
            break;
        }
        case Kind::While: {
            const auto head = nextLabel();
            const auto end = nextLabel();
            emit("label", {head});
            const auto condition = expression(*statement.expression);
            emit("jz", {condition, end});
            block(statement.body);
            emit("jmp", {head});
            emit("label", {end});
            break;
        }
        case Kind::LeftBrace:
            block(statement.body);
            break;
        default:
            throw std::logic_error("unexpected statement in generator");
        }
    }

    std::string expression(const Expr& expr) {
        if (expr.token.kind == Kind::Identifier) return expr.slot;
        if (!expr.left) return expr.token.text;
        const auto left = expression(*expr.left);
        const auto result = nextTemp();
        if (expr.token.kind == Kind::And || expr.token.kind == Kind::Or) {
            const auto done = nextLabel();
            emit("mov", {result, left});
            emit(expr.token.kind == Kind::And ? "jz" : "jnz", {left, done});
            emit("mov", {result, expression(*expr.right)});
            emit("label", {done});
        } else if (expr.right) {
            emit(expr.token.text, {result, left, expression(*expr.right)});
        } else {
            emit(expr.token.kind == Kind::Bang ? "not" : "neg", {result, left});
        }
        return result;
    }
};

}  // namespace

Diagnostic::Diagnostic(std::string phase, Position position, const std::string& message)
    : std::runtime_error(phase + ":" + std::to_string(position.line) + ":" +
                         std::to_string(position.column) + ": " + message),
      phase(std::move(phase)), position(position) {}

std::string compile(std::string_view source) {
    auto program = parse(source);
    check(program);
    return Generator().generate(program);
}

std::string readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open '" + path + "'");
    std::ostringstream contents;
    contents << input.rdbuf();
    if (input.bad() || contents.bad()) throw std::runtime_error("cannot read '" + path + "'");
    return contents.str();
}

void writeFile(const std::string& path, std::string_view contents) {
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("cannot open '" + path + "' for writing");
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.close();
    if (!output) throw std::runtime_error("cannot write '" + path + "'");
}

}  // namespace mini
