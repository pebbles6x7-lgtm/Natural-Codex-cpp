#include "match_process.hpp"

#include <algorithm>
#include <filesystem>

namespace desktop {
namespace {

std::wstring quote(const std::wstring& value) {
    std::wstring result = L"\"";
    std::size_t slashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') {
            ++slashes;
            continue;
        }
        result.append(ch == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        result += ch;
    }
    result.append(slashes * 2, L'\\');
    return result + L'"';
}

std::filesystem::path applicationDirectory() {
    std::wstring executable(32768, L'\0');
    const DWORD size = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
    executable.resize(size);
    return std::filesystem::path(executable).parent_path();
}

void closeHandle(HANDLE& handle) {
    if (handle) CloseHandle(handle);
    handle = nullptr;
}

} // namespace

void Screen::nextLine() {
    x = 0;
    if (y < rows - 1) {
        ++y;
    } else {
        std::move(cells.begin() + columns, cells.end(), cells.begin());
        std::fill(cells.end() - columns, cells.end(), Cell{});
    }
}

void Screen::escape(std::string_view sequence, char command) {
    auto number = [](std::string_view part, int fallback) {
        if (part.empty()) return fallback;
        int result = 0;
        for (char digit : part) {
            if (digit < '0' || digit > '9' || result > 1000) return fallback;
            result = result * 10 + digit - '0';
        }
        return result;
    };
    if (command == 'J' && sequence == "2") {
        cells.fill(Cell{});
        x = y = 0;
        frame = true;
    } else if (command == 'H') {
        const auto split = sequence.find(';');
        y = std::clamp(number(sequence.substr(0, split), 1) - 1, 0, rows - 1);
        x = split == sequence.npos ? 0 : std::clamp(number(sequence.substr(split + 1), 1) - 1, 0, columns - 1);
    } else if (command == 'm') {
        color = number(sequence, 37);
        if (color == 0 || color == 39) color = 37;
    }
}

void Screen::consume(std::string_view bytes) {
    pending.append(bytes);
    std::size_t i = 0;
    while (i < pending.size()) {
        const auto lead = static_cast<unsigned char>(pending[i]);
        if (lead == 27) {
            if (i + 1 >= pending.size()) break;
            if (pending[i + 1] != '[') { i += 2; continue; }
            std::size_t end = i + 2;
            while (end < pending.size() && (pending[end] < '@' || pending[end] > '~')) ++end;
            if (end == pending.size()) break;
            escape(std::string_view(pending).substr(i + 2, end - i - 2), pending[end]);
            i = end + 1;
            continue;
        }
        if (lead == '\r' || lead == '\n') {
            if (lead == '\r') x = 0;
            else nextLine();
            ++i;
            continue;
        }
        const int count = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
        if (i + count > pending.size()) break;
        if (lead >= 32 && x < columns) {
            Cell cell{};
            if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, pending.data() + i,
                                    count, cell.symbol, 2) == 0) cell.symbol[0] = L'?';
            cell.color = color;
            cells[y * columns + x++] = cell;
        }
        i += count;
    }
    pending.erase(0, i);
}

std::wstring Screen::line(int row) const {
    std::wstring result;
    for (int column = 0; column < columns; ++column) result += at(column, row).symbol;
    const auto last = result.find_last_not_of(L' ');
    return last == result.npos ? L"" : result.substr(0, last + 1);
}

MatchProcess::~MatchProcess() { stop(); }

bool MatchProcess::launch() {
    stop();
    display = Screen{};
    const auto folder = applicationDirectory();
    const auto engine = folder / L"codex.exe";
    std::wstring command = quote(engine.wstring());

    SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE childIn = nullptr;
    HANDLE childOut = nullptr;
    const bool pipes = CreatePipe(&childIn, &input, &inherit, 0) &&
                       CreatePipe(&output, &childOut, &inherit, 0) &&
                       SetHandleInformation(input, HANDLE_FLAG_INHERIT, 0) &&
                       SetHandleInformation(output, HANDLE_FLAG_INHERIT, 0);
    bool launched = false;
    if (pipes) {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = childIn;
        startup.hStdOutput = startup.hStdError = childOut;
        PROCESS_INFORMATION info{};
        launched = CreateProcessW(engine.c_str(), command.data(), nullptr, nullptr, TRUE,
                                  CREATE_NO_WINDOW, nullptr, folder.parent_path().c_str(),
                                  &startup, &info) != 0;
        if (launched) {
            process = info.hProcess;
            CloseHandle(info.hThread);
        }
    }
    closeHandle(childIn);
    closeHandle(childOut);
    if (!launched) stop();
    return launched;
}

bool MatchProcess::collect() {
    if (!output) return false;
    char buffer[8192];
    bool changed = false;
    for (int batch = 0; batch < 16; ++batch) {
        DWORD available = 0, length = 0;
        if (!PeekNamedPipe(output, nullptr, 0, nullptr, &available, nullptr) || !available ||
            !ReadFile(output, buffer, std::min(available, static_cast<DWORD>(sizeof buffer)), &length, nullptr) ||
            !length) break;
        display.consume(std::string_view(buffer, length));
        changed = true;
    }
    return changed;
}

bool MatchProcess::send(char key) {
    DWORD size = 0;
    return input && WriteFile(input, &key, 1, &size, nullptr) && size == 1;
}

bool MatchProcess::send(std::string_view text) {
    DWORD size = 0;
    return input && WriteFile(input, text.data(), static_cast<DWORD>(text.size()), &size, nullptr) &&
           size == text.size();
}

bool MatchProcess::alive() const { return process && WaitForSingleObject(process, 0) == WAIT_TIMEOUT; }

DWORD MatchProcess::exitCode() const {
    DWORD status = 0;
    if (process) GetExitCodeProcess(process, &status);
    return status;
}

void MatchProcess::stop() {
    if (alive()) TerminateProcess(process, 1);
    closeHandle(process);
    closeHandle(input);
    closeHandle(output);
}

} // namespace desktop
