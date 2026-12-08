#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace codex {

constexpr std::uint16_t kLanPort = 40426;
constexpr int kPlayColumns = 100;
constexpr int kPlayRows = 30;

class Canvas;

// Seat zero uses the host keyboard. All other seats are bound to a connection.
class LanRoom {
public:
    LanRoom(std::uint16_t port, std::string hostName, int seats);
    ~LanRoom();
    LanRoom(const LanRoom&) = delete;
    LanRoom& operator=(const LanRoom&) = delete;

    const std::vector<std::string>& getNames() const;
    void sendViews(int activeSeat, const Canvas& active, const Canvas& waiting, bool finished);
    char readKey(int seat);
    void close(const std::string& reason) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> connection;
};

bool validPlayerName(const std::string& name);
int joinLan(const std::string& address, std::uint16_t port, const std::string& name);

} // namespace codex
