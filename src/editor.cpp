#include "drone.hpp"
#include "minilang.hpp"

#include <curses.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

namespace mini {
namespace {

class Terminal {
public:
    Terminal() {
        const char* term = std::getenv("TERM");
        if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) || !term || !*term) {
            throw std::runtime_error("the editor requires an interactive terminal with TERM set");
        }
        if (!initscr()) throw std::runtime_error("cannot initialize terminal");
        cbreak();
        noecho();
        keypad(stdscr, true);
        set_escdelay(25);
        if (has_colors()) {
            start_color();
            use_default_colors();
            init_pair(1, COLOR_CYAN, -1);
            init_pair(2, COLOR_YELLOW, -1);
            init_pair(3, COLOR_GREEN, -1);
        }
    }
    ~Terminal() { endwin(); }
};

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> result;
    std::size_t start = 0;
    for (auto end = text.find('\n'); end != std::string::npos; end = text.find('\n', start)) {
        result.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    result.push_back(text.substr(start));
    return result;
}

void show(int row, int column, std::string text, int width) {
    if (column >= width || row < 0) return;
    for (char& c : text) {
        if (c == '\t') c = ' ';
        else if (static_cast<unsigned char>(c) < 32 || static_cast<unsigned char>(c) > 126) c = '?';
    }
    mvaddnstr(row, column, text.c_str(), width - column);
}

enum class Mode { Normal, Insert, Command };

class Editor {
public:
    explicit Editor(std::string path) : path(std::move(path)), buffer(lines(readFile(this->path))) {}

    int loop() {
        Terminal terminal;
        while (!quit) {
            draw();
            const int key = getch();
            if (key == KEY_RESIZE) continue;
            if (mode == Mode::Command) commandKey(key);
            else if (mode == Mode::Insert) insertKey(key);
            else normalKey(key);
        }
        return 0;
    }

private:
    static constexpr int gutter = 7;
    static constexpr int droneWidth = 36;
    static constexpr int droneMinimum = 80;
    std::string path;
    std::vector<std::string> buffer;
    std::vector<std::string> panel;
    std::string panelTitle = "Output";
    std::string status = "i insert | :w save | :run execute | :tac inspect | :drone play | :q quit";
    std::string command;
    std::string tac;
    std::string output;
    bool hasTac = false;
    bool dirty = false;
    bool quit = false;
    Mode mode = Mode::Normal;
    std::size_t row = 0;
    std::size_t column = 0;
    std::size_t top = 0;
    std::size_t left = 0;
    std::size_t panelTop = 0;
    std::optional<drone::Field> field;
    std::string order;
    std::string verdict;

    void draw() {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        if (height < 9 || width < 28) {
            show(0, 0, "Resize terminal to 28 x 9.", width);
            refresh();
            return;
        }
        const int panelRows = std::clamp(height / 3, 2, 9);
        const int sourceRows = height - panelRows - 3;
        const bool split = field && width >= droneMinimum;
        const int sourceWidth = split ? width - droneWidth : width;
        const auto visibleRows = static_cast<std::size_t>(sourceRows);
        const auto visibleColumns = static_cast<std::size_t>(sourceWidth - gutter);
        if (row < top) top = row;
        if (row - top >= visibleRows) top = row - visibleRows + 1;
        if (column < left) left = column;
        if (column - left >= visibleColumns) left = column - visibleColumns + 1;

        attron(A_REVERSE);
        show(0, 0, " MiniLang  |  " + std::filesystem::path(path).filename().string() +
             (dirty ? " [+]" : ""), width);
        attroff(A_REVERSE);
        for (int i = 0; i < sourceRows; ++i) {
            const auto line = top + static_cast<std::size_t>(i);
            if (line >= buffer.size()) break;
            attron(A_DIM);
            show(i + 1, 0, std::to_string(line + 1), gutter - 1);
            attroff(A_DIM);
            if (left < buffer[line].size()) show(i + 1, gutter, buffer[line].substr(left), sourceWidth);
        }
        if (split) drawDrone(sourceWidth, sourceRows, width);
        const int panelHeader = sourceRows + 1;
        attron(A_REVERSE);
        show(panelHeader, 0, " " + panelTitle + "  |  PgUp/PgDn", width);
        attroff(A_REVERSE);
        for (int i = 0; i < panelRows; ++i) {
            const auto line = panelTop + static_cast<std::size_t>(i);
            if (line < panel.size()) show(panelHeader + 1 + i, 0, panel[line], width);
        }
        if (mode == Mode::Command) {
            const auto visible = static_cast<std::size_t>(width - 2);
            const auto offset = command.size() > visible ? command.size() - visible : 0;
            show(height - 1, 0, ":" + command.substr(offset), width);
            move(height - 1, static_cast<int>(command.size() - offset) + 1);
        } else {
            show(height - 1, 0, (mode == Mode::Insert ? " INSERT  " : " NORMAL  ") + status, width - 1);
            move(static_cast<int>(row - top) + 1, gutter + static_cast<int>(column - left));
        }
        refresh();
    }

    void drawDrone(int x, int height, int width) {
        for (int i = 1; i <= height; ++i) mvaddch(i, x, ACS_VLINE);
        std::vector<std::string> text{"DRONE HARVEST", ""};
        for (const auto& line : lines(field->draw(false))) text.push_back(line);
        for (const auto& line : lines(field->score())) text.push_back(line);
        text.push_back("Order: " + order);
        text.push_back("");
        text.push_back("[ ] drone  . soil  , new  Y ripe");
        text.push_back("");
        const auto colon = verdict.find(": ");
        text.push_back(verdict.substr(0, colon));
        if (colon != std::string::npos) text.push_back(verdict.substr(colon + 2));
        for (int i = 0; i < height && i < static_cast<int>(text.size()); ++i) {
            const auto& line = text[static_cast<std::size_t>(i)];
            show(i + 1, x + 2, line, width);
            if (!has_colors() || i < 2 || i >= 2 + drone::rows) continue;
            for (std::size_t c = 0; c < line.size(); ++c) {
                const short pair = line[c] == 'Y' ? 2 : line[c] == ',' ? 3
                                   : line[c] == '[' || line[c] == ']' ? 1 : 0;
                if (pair != 0) mvchgat(i + 1, x + 2 + static_cast<int>(c), 1, A_BOLD, pair, nullptr);
            }
        }
    }

    void moveCursor(int key) {
        if (key == KEY_UP && row > 0) --row;
        if (key == KEY_DOWN && row + 1 < buffer.size()) ++row;
        if (key == KEY_LEFT && column > 0) --column;
        if (key == KEY_RIGHT && column < buffer[row].size()) ++column;
        column = std::min(column, buffer[row].size());
    }

    void normalKey(int key) {
        switch (key) {
        case 'h': moveCursor(KEY_LEFT); break;
        case 'j': moveCursor(KEY_DOWN); break;
        case 'k': moveCursor(KEY_UP); break;
        case 'l': moveCursor(KEY_RIGHT); break;
        case KEY_LEFT: case KEY_RIGHT: case KEY_UP: case KEY_DOWN: moveCursor(key); break;
        case 'i': mode = Mode::Insert; break;
        case ':': command.clear(); mode = Mode::Command; break;
        case KEY_PPAGE: if (panelTop > 0) --panelTop; break;
        case KEY_NPAGE: if (panelTop + 1 < panel.size()) ++panelTop; break;
        }
    }

    void changed() {
        dirty = true;
        hasTac = false;
        if (panelTitle == "TAC") display("Output", "");
    }

    void insertKey(int key) {
        if (key == 27) {
            mode = Mode::Normal;
        } else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN) {
            moveCursor(key);
        } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
            auto rest = buffer[row].substr(column);
            buffer[row].erase(column);
            buffer.insert(buffer.begin() + static_cast<std::ptrdiff_t>(row + 1), std::move(rest));
            ++row;
            column = 0;
            changed();
        } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
            if (column > 0) {
                buffer[row].erase(--column, 1);
                changed();
            } else if (row > 0) {
                column = buffer[row - 1].size();
                buffer[row - 1] += buffer[row];
                buffer.erase(buffer.begin() + static_cast<std::ptrdiff_t>(row));
                --row;
                changed();
            }
        } else if (key == '\t' || (key >= 32 && key <= 126)) {
            buffer[row].insert(column++, 1, static_cast<char>(key));
            changed();
        }
    }

    std::string source() const {
        std::ostringstream out;
        for (std::size_t i = 0; i < buffer.size(); ++i) {
            if (i > 0) out << '\n';
            out << buffer[i];
        }
        return out.str();
    }

    void display(std::string title, const std::string& text) {
        panelTitle = std::move(title);
        panel = lines(text);
        panelTop = 0;
    }

    bool execute() {
        hasTac = false;
        bool compiled = false;
        try {
            tac = compile(source());
            compiled = hasTac = true;
            output = run(tac);
            display("Program output", output);
            status = "Execution completed";
            return true;
        } catch (const Diagnostic& error) {
            if (!compiled) {
                row = std::min(error.position.line - 1, buffer.size() - 1);
                column = std::min(error.position.column - 1, buffer[row].size());
                status = "Cursor at " + std::to_string(row + 1) + ":" + std::to_string(column + 1);
            } else {
                status = "Execution failed";
            }
            display("Diagnostic", error.what());
        }
        return false;
    }

    // Runs the buffer and follows its output one order at a time.
    void play() {
        if (getmaxx(stdscr) < droneMinimum) {
            status = "Widen the terminal to " + std::to_string(droneMinimum) + " columns.";
            return;
        }
        if (!execute()) return;
        field.emplace();
        order = "start";
        verdict.clear();
        std::istringstream orders(output);
        std::string next;
        bool stopped = false;
        timeout(300);
        try {
            while (!stopped && field->active() && std::getline(orders, next)) {
                status = "Drone flying | any key stops";
                draw();
                int key = getch();
                while (key == KEY_RESIZE) {
                    draw();
                    key = getch();
                }
                if (key != ERR) stopped = true;
                else order = field->obey(next);
            }
            verdict = stopped ? "Stopped" : field->verdict();
            status = stopped ? "Drone stopped" : "Drone finished";
        } catch (const std::exception& error) {
            display("Diagnostic", error.what());
            status = "Drone stopped by an unknown order";
        }
        timeout(-1);
    }

    void commandKey(int key) {
        if (key == 27) {
            mode = Mode::Normal;
        } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
            if (!command.empty()) command.pop_back();
        } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
            mode = Mode::Normal;
            if (command == "q!") quit = true;
            else if (command == "q") {
                if (dirty) status = "Unsaved changes. Use :w or :q!.";
                else quit = true;
            } else if (command == "w") {
                try {
                    writeFile(path, source());
                    dirty = false;
                    status = "Saved";
                } catch (const std::exception& error) {
                    display("Diagnostic", error.what());
                    status = "Save failed";
                }
            } else if (command == "run") {
                execute();
            } else if (command == "drone") {
                play();
            } else if (command == "tac") {
                if (hasTac) display("TAC", tac);
                else status = "Run :run to generate TAC for this buffer.";
            } else {
                status = "Unknown command";
            }
        } else if (key >= 32 && key <= 126) {
            command.push_back(static_cast<char>(key));
        }
    }
};

}  // namespace

int edit(const std::string& path) {
    return Editor(path).loop();
}

}  // namespace mini
