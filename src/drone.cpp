// Plays a MiniLang program as drone orders. The compiler and the runner are
// used unchanged: each printed integer is one order.
#include "drone.hpp"
#include "minilang.hpp"

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unistd.h>

namespace {

using mini::drone::Field;

void show(const Field& field, const std::string& note) {
    std::cout << "\033[H\033[2J  DRONE HARVEST\n\n" << field.draw(true) << "\n  " << field.score()
              << "\n  Order: " << note << "\n\n  [ ] drone   . soil   , sprout   Y ripe\n"
              << std::flush;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view option = argc == 3 ? argv[2] : "";
    if (argc < 2 || argc > 3 || (argc == 3 && option != "--final")) {
        std::cerr << "Usage: minilang_drone PROGRAM.src [--final]\n";
        return 2;
    }
    const bool animate = option != "--final" && isatty(STDOUT_FILENO) != 0;
    try {
        std::istringstream orders(mini::run(mini::compile(mini::readFile(argv[1]))));
        Field field;
        std::string order;
        if (animate) show(field, "start");
        while (field.active() && std::getline(orders, order)) {
            const auto note = field.obey(order);
            if (animate) {
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
                show(field, note);
            }
        }
        if (!animate) std::cout << field.draw(false) << field.score() << '\n';
        std::cout << (animate ? "\n  " : "")
                  << field.verdict() << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
