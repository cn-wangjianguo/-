#include "Server.h"

#include "Logger.h"
#include "Protocol.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

TcpServer::TcpServer(const ServerConfig &config, Services &services)
    : config_(config), services_(services), running_(false) {}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) {
        LOG_ERROR("socket failed: " << std::strerror(errno));
        return false;
    }
    int on = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(config_.port);
    addr.sin_addr.s_addr = config_.ip == "0.0.0.0" ? INADDR_ANY : ::inet_addr(config_.ip.c_str());
    if (::bind(listenFd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        LOG_ERROR("bind failed: " << std::strerror(errno));
        ::close(listenFd_);
        listenFd_ = -1;
        return false;
    }
    if (::listen(listenFd_, 128) < 0) {
        LOG_ERROR("listen failed: " << std::strerror(errno));
        ::close(listenFd_);
        listenFd_ = -1;
        return false;
    }

    running_ = true;
    acceptThread_ = std::thread(&TcpServer::acceptLoop, this);
    LOG_INFO("server listening on " << config_.ip << ":" << config_.port);
    return true;
}

void TcpServer::stop() {
    if (!running_) {
        return;
    }
    running_ = false;
    if (listenFd_ >= 0) {
        ::shutdown(listenFd_, SHUT_RDWR);
        ::close(listenFd_);
        listenFd_ = -1;
    }
    if (acceptThread_.joinable()) {
        acceptThread_.join();
    }
    for (std::thread &thread : clientThreads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

void TcpServer::acceptLoop() {
    while (running_) {
        sockaddr_in peer;
        socklen_t len = sizeof(peer);
        int fd = ::accept(listenFd_, reinterpret_cast<sockaddr *>(&peer), &len);
        if (fd < 0) {
            if (running_) {
                LOG_WARN("accept failed: " << std::strerror(errno));
            }
            continue;
        }
        char ip[64] = {0};
        ::inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        std::string clientIp = ip;
        LOG_INFO("client connected: " << clientIp);
        clientThreads_.push_back(std::thread(&TcpServer::handleClient, this, fd, clientIp));
    }
}

void TcpServer::handleClient(int fd, std::string clientIp) {
    while (running_) {
        char header[8];
        if (!readExact(fd, header, sizeof(header))) {
            break;
        }
        uint32_t type = 0;
        uint32_t length = 0;
        if (!Protocol::decodeHeader(header, type, length)) {
            Packet packet;
            packet.type = MSG_ERROR_RESP;
            packet.value = encodeFields({{"code", "-1"}, {"message", "invalid packet length"}});
            writeAll(fd, Protocol::encode(packet.type, packet.value));
            break;
        }
        std::string body;
        body.resize(length);
        if (length > 0 && !readExact(fd, &body[0], length)) {
            break;
        }
        Packet response = services_.handle(type, body, clientIp);
        if (!writeAll(fd, Protocol::encode(response.type, response.value))) {
            break;
        }
    }
    LOG_INFO("client disconnected: " << clientIp);
    ::close(fd);
}

bool TcpServer::readExact(int fd, char *buffer, size_t bytes) {
    size_t done = 0;
    while (done < bytes) {
        ssize_t n = ::recv(fd, buffer + done, bytes - done, 0);
        if (n == 0) {
            return false;
        }
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        done += static_cast<size_t>(n);
    }
    return true;
}

bool TcpServer::writeAll(int fd, const std::string &data) {
    size_t done = 0;
    while (done < data.size()) {
        ssize_t n = ::send(fd, data.data() + done, data.size() - done, 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            return false;
        }
        done += static_cast<size_t>(n);
    }
    return true;
}
