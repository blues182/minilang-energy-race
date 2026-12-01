#pragma once

// The field and rules of Drone Harvest. The standalone game and the editor
// both follow the integers a MiniLang program prints.
#include <array>
#include <stdexcept>
#include <string>

namespace mini::drone {

constexpr int columns = 5;
constexpr int rows = 3;
constexpr int capacity = 60;
constexpr int ripeAge = 3;
constexpr int goal = columns * rows;

class Field {
public:
    // Returns the description of the order; throws on an unknown one.
    std::string obey(const std::string& order) {
        const bool known = order.size() == 1 && order[0] >= '1' && order[0] <= '7';
        if (!known) {
            throw std::runtime_error("unknown order: " + order + " (print 1 to 7)");
        }
        ++tick_;
        --battery_;
        int& crop = planted_[static_cast<std::size_t>(y_ * columns + x_)];
        switch (order[0]) {
        case '1': return move(1, 0, "right");
        case '2': return move(-1, 0, "left");
        case '3': return move(0, -1, "up");
        case '4': return move(0, 1, "down");
        case '5':
            if (crop != 0) return "plant: already planted";
            crop = tick_;
            return "plant";
        case '6':
            if (crop == 0) return "harvest: nothing here";
            if (tick_ - crop < ripeAge) return "harvest: not ripe";
            crop = 0;
            ++harvested_;
            return "harvest: +1";
        default: return "wait";
        }
    }

    bool active() const { return battery_ > 0 && harvested_ < goal; }
    bool won() const { return harvested_ >= goal; }

    std::string verdict() const {
        return won()           ? "YOU WIN"
               : battery_ == 0 ? "YOU LOSE: battery empty"
                               : "YOU LOSE: the program ended before the goal";
    }

    std::string score() const {
        return "Harvested " + std::to_string(harvested_) + "/" + std::to_string(goal) +
               "   Battery " + std::to_string(battery_) + "/" + std::to_string(capacity);
    }

    std::string draw(bool color) const {
        std::string out;
        for (int y = 0; y < rows; ++y) {
            out += "  ";
            for (int x = 0; x < columns; ++x) {
                const int crop = planted_[static_cast<std::size_t>(y * columns + x)];
                const bool ripe = crop != 0 && tick_ + 1 - crop >= ripeAge;
                const char symbol = crop == 0 ? '.' : ripe ? 'Y' : ',';
                const bool here = x == x_ && y == y_;
                if (color) out += here ? "\033[1;36m" : ripe ? "\033[1;33m" : crop ? "\033[32m" : "\033[2m";
                out += here ? std::string("[") + symbol + "]" : std::string(" ") + symbol + " ";
                if (color) out += "\033[0m";
                out += ' ';
            }
            out += '\n';
        }
        return out;
    }

private:
    std::string move(int dx, int dy, const std::string& name) {
        if (x_ + dx < 0 || x_ + dx >= columns || y_ + dy < 0 || y_ + dy >= rows) {
            return name + ": edge of the field";
        }
        x_ += dx;
        y_ += dy;
        return name;
    }

    std::array<int, goal> planted_{};  // tick of planting, 0 when empty
    int x_ = 0;
    int y_ = 0;
    int tick_ = 0;
    int battery_ = capacity;
    int harvested_ = 0;
};

}  // namespace mini::drone
