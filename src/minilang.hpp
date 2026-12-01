#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

namespace mini {

struct Position {
    std::size_t line = 1;
    std::size_t column = 1;
};

class Diagnostic : public std::runtime_error {
public:
    Diagnostic(std::string phase, Position position, const std::string& message);
    const std::string phase;
    const Position position;
};

std::string compile(std::string_view source);
std::string run(std::string_view tac);
std::string readFile(const std::string& path);
void writeFile(const std::string& path, std::string_view contents);

#ifdef MINI_EDITOR
int edit(const std::string& path);
#endif

}  // namespace mini
