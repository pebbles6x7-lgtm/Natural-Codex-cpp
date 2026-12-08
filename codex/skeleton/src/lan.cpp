#include "lan.hpp"

#include "view.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace codex {
namespace {

#ifdef _WIN32
using NativeSocket = SOCKET;
constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
#else
using NativeSocket = int;
constexpr NativeSocket kInvalidSocket = -1;
#endif

constexpr std::string_view kVersion = "CN1 ";
constexpr std::size_t kMaxPayload = 65536;
constexpr int kIoTimeout = 5000;

class SocketRuntime {
public:
    SocketRuntime() {
#ifdef _WIN32
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("could not start Winsock");
        }
#endif
    }

    ~SocketRuntime() {
#ifdef _WIN32
        WSACleanup();
#endif
    }
};

struct Message {
    char kind;
    std::string body;
};

class Socket {
public:
    explicit Socket(NativeSocket handle) : handle(handle) {
        if (handle == kInvalidSocket) throw std::runtime_error("could not open a socket");
    }

    Socket(Socket&& other) noexcept : handle(std::exchange(other.handle, kInvalidSocket)) {}
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    ~Socket() {
        if (handle == kInvalidSocket) return;
#ifdef _WIN32
        closesocket(handle);
#else
        ::close(handle);
#endif
    }

    static Socket listenOn(std::uint16_t port) {
        Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
        const int enabled = 1;
#ifdef _WIN32
        setsockopt(server.handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                   reinterpret_cast<const char*>(&enabled), sizeof(enabled));
#else
        setsockopt(server.handle, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
#endif
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        if (::bind(server.handle, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0 ||
            ::listen(server.handle, 4) != 0) {
            throw std::runtime_error("could not listen on port " + std::to_string(port));
        }
        return server;
    }

    static Socket connectTo(const std::string& ip, std::uint16_t port) {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
            throw std::runtime_error("enter the host's IPv4 address, for example 192.168.1.10");
        }
        Socket peer(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
        if (::connect(peer.handle, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
            throw std::runtime_error("could not connect to " + ip + ':' + std::to_string(port));
        }
        peer.configure();
        return peer;
    }

    Socket acceptPeer() const {
        Socket peer(::accept(handle, nullptr, nullptr));
        peer.configure();
        return peer;
    }

    bool ready(int milliseconds) const {
        fd_set readers;
        FD_ZERO(&readers);
        FD_SET(handle, &readers);
        timeval interval{milliseconds / 1000, (milliseconds % 1000) * 1000};
#ifdef _WIN32
        const int count = ::select(0, &readers, nullptr, nullptr, &interval);
#else
        const int count = ::select(handle + 1, &readers, nullptr, nullptr, &interval);
#endif
        if (count < 0) throw std::runtime_error("socket wait failed");
        return count != 0;
    }

    void sendMessage(char kind, std::string_view body) const {
        if (body.size() > kMaxPayload) throw std::runtime_error("room message is too large");
        const auto size = static_cast<std::uint32_t>(body.size());
        const std::array<char, 5> header{kind, static_cast<char>(size >> 24),
            static_cast<char>(size >> 16), static_cast<char>(size >> 8), static_cast<char>(size)};
        write(header.data(), header.size());
        write(body.data(), body.size());
    }

    Message receiveMessage(int startTimeout = -1) const {
        if (startTimeout >= 0 && !ready(startTimeout)) throw std::runtime_error("room timed out");
        std::array<unsigned char, 5> header{};
        read(reinterpret_cast<char*>(header.data()), 1, startTimeout);
        read(reinterpret_cast<char*>(header.data()) + 1, 4, kIoTimeout);
        std::uint32_t size = 0;
        for (std::size_t i = 1; i < header.size(); ++i) size = (size << 8) | header[i];
        if (size > kMaxPayload) throw std::runtime_error("invalid room message size");
        Message message{static_cast<char>(header[0]), std::string(size, '\0')};
        read(message.body.data(), size, kIoTimeout);
        return message;
    }

private:
    void configure() const {
        const int enabled = 1;
        setsockopt(handle, IPPROTO_TCP, TCP_NODELAY,
                   reinterpret_cast<const char*>(&enabled), sizeof(enabled));
#ifdef _WIN32
        const DWORD timeout = kIoTimeout;
#else
        const timeval timeout{kIoTimeout / 1000, 0};
#ifdef SO_NOSIGPIPE
        setsockopt(handle, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled));
#endif
#endif
        setsockopt(handle, SOL_SOCKET, SO_SNDTIMEO,
                   reinterpret_cast<const char*>(&timeout), sizeof(timeout));
    }

    void write(const char* data, std::size_t size) const {
#ifdef MSG_NOSIGNAL
        constexpr int flags = MSG_NOSIGNAL;
#else
        constexpr int flags = 0;
#endif
        while (size != 0) {
            const auto sent = ::send(handle, data, static_cast<int>(size), flags);
            if (sent <= 0) throw std::runtime_error("a player disconnected or stopped receiving");
            data += sent;
            size -= static_cast<std::size_t>(sent);
        }
    }

    void read(char* data, std::size_t size, int timeout) const {
        while (size != 0) {
            if (timeout >= 0 && !ready(timeout)) throw std::runtime_error("incomplete room message");
            const auto received = ::recv(handle, data, static_cast<int>(size), 0);
            if (received <= 0) throw std::runtime_error("connection closed");
            data += received;
            size -= static_cast<std::size_t>(received);
        }
    }

    NativeSocket handle;
};

bool safeText(std::string_view text, bool allowColor = false) {
    for (std::size_t i = 0; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i++]);
        if (first == 27 && allowColor) {
            if (i == text.size() || text[i++] != '[') return false;
            const std::size_t start = i;
            while (i < text.size() && ((text[i] >= '0' && text[i] <= '9') || text[i] == ';')) ++i;
            if (i == text.size() || i - start > 8 || (text[i] != 'H' && text[i] != 'm')) return false;
            ++i;
            continue;
        }
        if (first < 0x80) {
            if (first < 0x20 || first == 0x7f) return false;
            continue;
        }
        if (first < 0xc2 || first > 0xf4) return false;
        const int count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
        std::uint32_t point = first & (0x7f >> (count + 1));
        for (int byte = 0; byte < count; ++byte) {
            if (i == text.size()) return false;
            const auto next = static_cast<unsigned char>(text[i++]);
            if ((next & 0xc0) != 0x80) return false;
            point = (point << 6) | (next & 0x3f);
        }
        const std::uint32_t minimum = count == 1 ? 0xa0 : count == 2 ? 0x800 : 0x10000;
        if (point < minimum || point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff)) return false;
    }
    return true;
}

bool allowedKey(char key) {
    return std::string_view("123456UDLRrwh Q").find(key) != std::string_view::npos;
}

void reject(const Socket& peer, const std::string& reason) noexcept {
    try {
        peer.sendMessage('X', reason);
    } catch (const std::exception&) {
        // The peer can already be gone. Socket destruction still closes the connection.
    }
}

} // namespace

struct LanRoom::Impl {
    SocketRuntime runtime;
    std::vector<Socket> peers;
    std::vector<std::string> names;
};

bool validPlayerName(const std::string& name) {
    return !name.empty() && name.size() <= 18 && name.find_first_not_of(' ') != std::string::npos &&
           safeText(name);
}

LanRoom::LanRoom(std::uint16_t port, std::string hostName, int seats)
    : connection(std::make_unique<Impl>()) {
    if (!validPlayerName(hostName) || seats < 2 || seats > 4 || port == 0) {
        throw std::runtime_error("invalid room settings");
    }
    connection->names.push_back(std::move(hostName));
    const Socket listener = Socket::listenOn(port);
    std::cout << "LAN room open on port " << port << ". Share this computer's LAN IPv4 address.\n"
              << "Use 127.0.0.1 for another terminal on this computer. Ctrl+C closes the lobby.\n"
              << "1/" << seats << " seats ready\n" << std::flush;
    while (static_cast<int>(connection->names.size()) < seats) {
        if (!listener.ready(250)) {
            for (const Socket& peer : connection->peers) {
                if (peer.ready(0)) {
                    close("A player left the lobby.");
                    throw std::runtime_error("a player left the lobby");
                }
            }
            continue;
        }
        Socket peer = listener.acceptPeer();
        std::string name;
        try {
            const Message hello = peer.receiveMessage(kIoTimeout);
            if (hello.kind == 'J' && hello.body.compare(0, kVersion.size(), kVersion) == 0) {
                name = hello.body.substr(kVersion.size());
            }
            if (!validPlayerName(name)) {
                reject(peer, "Invalid player name or incompatible room protocol.");
                continue;
            }
            if (std::find(connection->names.begin(), connection->names.end(), name) !=
                connection->names.end()) {
                reject(peer, "That name is taken. Join again with a different name.");
                continue;
            }
            peer.sendMessage('L', "Joined as " + name + ". Waiting for the room to fill.");
        } catch (const std::exception&) {
            reject(peer, "Join timed out or the connection closed.");
            continue;
        }
        connection->peers.push_back(std::move(peer));
        connection->names.push_back(name);
        const std::string status = std::to_string(connection->names.size()) + '/' +
                                   std::to_string(seats) + " seats ready (" + name + " joined)";
        std::cout << status << '\n' << std::flush;
        for (const Socket& joined : connection->peers) joined.sendMessage('L', status);
    }
}

LanRoom::~LanRoom() = default;

const std::vector<std::string>& LanRoom::getNames() const { return connection->names; }

void LanRoom::sendViews(int activeSeat, const Canvas& active, const Canvas& waiting, bool finished) {
    const Canvas blank(kPlayColumns, kPlayRows);
    const std::string activeFrame = active.toAnsi(blank);
    const std::string waitingFrame = finished ? std::string{} : waiting.toAnsi(blank);
    for (std::size_t i = 0; i < connection->peers.size(); ++i) {
        const bool acting = activeSeat == static_cast<int>(i) + 1;
        connection->peers[i].sendMessage(finished ? 'F' : acting ? 'T' : 'W',
                                          finished || acting ? activeFrame : waitingFrame);
    }
}

char LanRoom::readKey(int seat) {
    const Socket& current = connection->peers.at(static_cast<std::size_t>(seat - 1));
    while (!current.ready(100)) {
        for (const Socket& peer : connection->peers) {
            if (&peer != &current && peer.ready(0)) {
                throw std::runtime_error("a waiting player left the room or sent input out of turn");
            }
        }
    }
    const Message message = current.receiveMessage(kIoTimeout);
    if (message.kind != 'K' || message.body.size() != 1 || !allowedKey(message.body.front())) {
        throw std::runtime_error("invalid input from the active player");
    }
    return message.body.front();
}

void LanRoom::close(const std::string& reason) noexcept {
    for (const Socket& peer : connection->peers) reject(peer, reason);
    connection->peers.clear();
}

int joinLan(const std::string& address, std::uint16_t port, const std::string& name) {
    if (!validPlayerName(name) || port == 0) throw std::runtime_error("invalid room settings");
    Terminal terminal;
    if (terminal.getColumns() < kPlayColumns || terminal.getRows() < kPlayRows) {
        throw std::runtime_error("resize the terminal to 100x30 before joining");
    }
    const SocketRuntime runtime;
    const Socket peer = Socket::connectTo(address, port);
    peer.sendMessage('J', std::string(kVersion) + name);
    while (true) {
        const Message message = peer.receiveMessage();
        if (message.kind == 'L' || message.kind == 'X') {
            if (!safeText(message.body)) throw std::runtime_error("invalid room notice");
            std::cout << "\r\n" << message.body << "\r\n" << std::flush;
            if (message.kind == 'X') return 1;
            continue;
        }
        if (message.kind != 'T' && message.kind != 'W' && message.kind != 'F') {
            throw std::runtime_error("unknown room message");
        }
        if (!safeText(message.body, true)) throw std::runtime_error("invalid room view");
        std::cout << "\x1b[0m\x1b[2J\x1b[H" << message.body << std::flush;
        if (message.kind == 'F') {
            std::cout << "\x1b[30;1HPress Q to exit." << std::flush;
            char key;
            do { key = terminal.readKey(); } while (key != 0 && key != 'Q');
            return 0;
        }
        if (message.kind == 'W') continue;
        char key = 0;
        do { key = terminal.readKey(); } while (key != 0 && !allowedKey(key));
        if (key == 0) return 1;
        peer.sendMessage('K', std::string_view(&key, 1));
        if (key == 'Q') return 0;
    }
}

} // namespace codex
