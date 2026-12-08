#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace desktop {

class Screen {
public:
    static constexpr int columns = 100;
    static constexpr int rows = 30;

    struct Cell {
        wchar_t symbol[3] = {L' ', 0, 0};
        int color = 37;
    };

    void consume(std::string_view bytes);
    const Cell& at(int column, int row) const { return cells[row * columns + column]; }
    std::wstring line(int y) const;
    bool hasFrame() const { return frame; }

private:
    void escape(std::string_view sequence, char command);
    void nextLine();
    std::array<Cell, columns * rows> cells{};
    std::string pending;
    int x = 0;
    int y = 0;
    int color = 37;
    bool frame = false;
};

class MatchProcess {
public:
    MatchProcess() = default;
    ~MatchProcess();
    MatchProcess(const MatchProcess&) = delete;
    MatchProcess& operator=(const MatchProcess&) = delete;

    bool launch(const std::vector<std::wstring>& arguments);
    bool collect();
    bool send(char key);
    bool alive() const;
    void stop();
    const Screen& screen() const { return display; }
    DWORD exitCode() const;

private:
    HANDLE process = nullptr;
    HANDLE input = nullptr;
    HANDLE output = nullptr;
    Screen display;
};

} // namespace desktop
