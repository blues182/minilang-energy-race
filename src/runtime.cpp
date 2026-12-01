#include "minilang.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace mini {
namespace {

using Value = std::variant<std::int32_t, bool>;
using Slots = std::unordered_map<std::string, Value>;
using Labels = std::unordered_map<std::string, std::size_t>;

struct Instruction {
    std::string op;
    std::vector<std::string> args;
    std::size_t line;
};

[[noreturn]] void fail(const Instruction& instruction, const std::string& message) {
    throw Diagnostic("runtime", {instruction.line, 1}, message);
}

bool name(std::string_view text, std::string_view prefixes) {
    return text.size() > 1 && prefixes.find(text.front()) != std::string_view::npos &&
           std::all_of(text.begin() + 1, text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::optional<Value> literal(std::string_view text) {
    if (text == "true") return Value{true};
    if (text == "false") return Value{false};
    std::int32_t number = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    if (result.ec == std::errc{} && result.ptr == end) return Value{number};
    return std::nullopt;
}

const std::string& format(const Instruction& instruction) {
    static const std::unordered_map<std::string, std::string> formats{
        {"mov", "dv"}, {"print", "v"}, {"label", "l"}, {"jmp", "l"},
        {"jz", "vl"}, {"jnz", "vl"}, {"neg", "dv"}, {"not", "dv"},
        {"+", "dvv"}, {"-", "dvv"}, {"*", "dvv"}, {"/", "dvv"},
        {"<", "dvv"}, {"<=", "dvv"}, {">", "dvv"}, {">=", "dvv"},
        {"==", "dvv"}, {"!=", "dvv"}
    };
    const auto found = formats.find(instruction.op);
    if (found == formats.end()) fail(instruction, "unknown opcode '" + instruction.op + "'");
    return found->second;
}

std::vector<Instruction> load(std::string_view tac, Labels& labels) {
    std::istringstream input{std::string(tac)};
    std::vector<Instruction> program;
    std::string text;
    std::size_t line = 0;
    while (std::getline(input, text)) {
        ++line;
        std::istringstream fields(text);
        Instruction instruction{{}, {}, line};
        if (!(fields >> instruction.op)) continue;
        for (std::string arg; fields >> arg;) instruction.args.push_back(std::move(arg));
        const auto& shape = format(instruction);
        if (shape.size() != instruction.args.size()) fail(instruction, "wrong operand count");
        for (std::size_t i = 0; i < shape.size(); ++i) {
            const auto& arg = instruction.args[i];
            if (shape[i] == 'l' && name(arg, "L")) continue;
            if (shape[i] != 'l' && name(arg, "vt")) continue;
            if (shape[i] == 'v' && literal(arg)) continue;
            fail(instruction, "invalid operand '" + arg + "'");
        }
        if (instruction.op == "label" && !labels.emplace(instruction.args[0], program.size()).second) {
            fail(instruction, "duplicate label '" + instruction.args[0] + "'");
        }
        program.push_back(std::move(instruction));
    }
    for (const auto& instruction : program) {
        if (instruction.op != "label" && format(instruction).back() == 'l' &&
            labels.count(instruction.args.back()) == 0) {
            fail(instruction, "unknown label '" + instruction.args.back() + "'");
        }
    }
    return program;
}

Value operand(const Instruction& instruction, const Slots& slots, std::size_t index) {
    const auto& arg = instruction.args[index];
    if (const auto constant = literal(arg)) return *constant;
    const auto found = slots.find(arg);
    if (found == slots.end()) fail(instruction, "uninitialized operand '" + arg + "'");
    return found->second;
}

template<typename T>
T as(const Instruction& instruction, Value value) {
    const auto typed = std::get_if<T>(&value);
    if (!typed) fail(instruction, "wrong operand type for '" + instruction.op + "'");
    return *typed;
}

std::int32_t checked(const Instruction& instruction, std::int64_t value) {
    if (value < std::numeric_limits<std::int32_t>::min() ||
        value > std::numeric_limits<std::int32_t>::max()) {
        fail(instruction, "signed 32-bit integer overflow");
    }
    return static_cast<std::int32_t>(value);
}

Value compute(const Instruction& instruction, const Slots& slots) {
    const auto& op = instruction.op;
    const Value left = operand(instruction, slots, 1);
    if (op == "mov") return left;
    if (op == "not") return !as<bool>(instruction, left);
    if (op == "neg") return checked(instruction, -std::int64_t{as<std::int32_t>(instruction, left)});
    const Value right = operand(instruction, slots, 2);
    if (op == "==" || op == "!=") {
        if (left.index() != right.index()) fail(instruction, "equality operand types differ");
        return op == "==" ? left == right : left != right;
    }
    const std::int64_t a = as<std::int32_t>(instruction, left);
    const std::int64_t b = as<std::int32_t>(instruction, right);
    if (op == "+") return checked(instruction, a + b);
    if (op == "-") return checked(instruction, a - b);
    if (op == "*") return checked(instruction, a * b);
    if (op == "/") {
        if (b == 0) fail(instruction, "division by zero");
        return checked(instruction, a / b);
    }
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    if (op == ">=") return a >= b;
    throw std::logic_error("unexpected opcode in interpreter");
}

}  // namespace

std::string run(std::string_view tac) {
    Labels labels;
    const auto program = load(tac, labels);
    Slots slots;
    std::ostringstream output;
    output << std::boolalpha;
    std::size_t pc = 0;
    std::size_t steps = 0;
    while (pc < program.size()) {
        const auto& instruction = program[pc++];
        if (++steps > 1000000) fail(instruction, "execution limit of 1000000 instructions exceeded");
        const auto& op = instruction.op;
        if (op == "label") continue;
        if (op == "jmp") {
            pc = labels.at(instruction.args[0]);
        } else if (op == "jz" || op == "jnz") {
            const bool value = as<bool>(instruction, operand(instruction, slots, 0));
            if (value == (op == "jnz")) pc = labels.at(instruction.args[1]);
        } else if (op == "print") {
            const auto value = operand(instruction, slots, 0);
            std::visit([&output](auto item) { output << item << '\n'; }, value);
        } else {
            slots[instruction.args[0]] = compute(instruction, slots);
        }
    }
    return output.str();
}

}  // namespace mini
