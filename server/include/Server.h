#ifndef SMARTHOME_SERVER_H
#define SMARTHOME_SERVER_H

#include "Config.h"
#include "Services.h"

#include <atomic>
#include <string>
#include <thread>
#include <vector>

class TcpServer {
public:
    TcpServer(const ServerConfig &config, Services &services);
    ~TcpServer();

    bool start();
    void stop();

private:
    void acceptLoop();
    void handleClient(int fd, std::string clientIp);
    bool readExact(int fd, char *buffer, size_t bytes);
    bool writeAll(int fd, const std::string &data);

    ServerConfig config_;
    Services &services_;
    int listenFd_ = -1;
    std::atomic<bool> running_;
    std::thread acceptThread_;
    std::vector<std::thread> clientThreads_;
};

#endif
