#ifndef SMARTHOME_CONFIG_H
#define SMARTHOME_CONFIG_H

#include <cstdint>
#include <map>
#include <string>

struct ServerConfig {
    std::string ip = "0.0.0.0";
    uint16_t port = 8000;
    int threadNum = 4;
    int taskNum = 10000;
    std::string videoPath = "./data/recordings";
    std::string logFile = "./logs/server.log";

    std::string dbHost = "127.0.0.1";
    uint16_t dbPort = 3306;
    std::string dbUser = "smarthome_app";
    std::string dbPassword;
    std::string dbName = "smarthome_app";

    std::string cameraSecret;
    std::string ffmpegBin = "ffmpeg";
    int recordSegmentSeconds = 10;
    int recordMaxSeconds = 60;
};

class Config {
public:
    bool load(const std::string &path);
    const ServerConfig &values() const { return config_; }
    const std::string &path() const { return path_; }

private:
    std::string path_;
    ServerConfig config_;
};

#endif
