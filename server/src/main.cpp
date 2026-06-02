#include "Config.h"
#include "Database.h"
#include "Logger.h"
#include "Server.h"
#include "Services.h"
#include "Utils.h"

#include <csignal>
#include <iostream>
#include <thread>

namespace {
volatile std::sig_atomic_t g_stop = 0;

void onSignal(int) {
    g_stop = 1;
}
}

int main(int argc, char **argv) {
    std::string configPath = argc > 1 ? argv[1] : "./conf/server.conf";
    Config config;
    if (!config.load(configPath)) {
        std::cerr << "failed to load config: " << configPath << std::endl;
        return 1;
    }

    ensureDirectory(config.values().videoPath);
    Logger::instance().open(config.values().logFile);
    LOG_INFO("SmartHomeMonitorServer starting with config " << configPath);

    Database db;
    if (!db.connect(config.values())) {
        LOG_ERROR("database connect failed: " << db.lastError());
        return 2;
    }

    Services services(db, config.values());
    TcpServer server(config.values(), services);
    if (!server.start()) {
        return 3;
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    while (!g_stop) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    LOG_INFO("SmartHomeMonitorServer stopping");
    server.stop();
    return 0;
}
