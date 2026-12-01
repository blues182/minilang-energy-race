#include "minilang.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view command = argc > 1 ? argv[1] : "";
    try {
        if (command == "compile" && argc == 5 && std::string_view(argv[3]) == "-o") {
            const auto tac = mini::compile(mini::readFile(argv[2]));
            mini::writeFile(argv[4], tac);
            return 0;
        }
        if (command == "run" && argc == 3) {
            std::cout << mini::run(mini::readFile(argv[2]));
            return 0;
        }
        if (command == "edit" && argc == 3) {
#ifdef MINI_EDITOR
            return mini::edit(argv[2]);
#else
            std::cerr << "editor unavailable in this build (curses support required)\n";
            return 1;
#endif
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cerr << "Usage:\n  minilang compile INPUT.src -o OUTPUT.tac\n"
              << "  minilang run INPUT.tac\n  minilang edit INPUT.src\n";
    return 2;
}
