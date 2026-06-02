#include "Config.h"
#include "Utils.h"

#include <fstream>
#include <sstream>

bool Config::load(const std::string &path) {
    path_ = path;
    std::ifstream in(path.c_str());
    if (!in) {
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line = line.substr(0, comment);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        std::istringstream iss(line);
        std::string key;
        std::string value;
        iss >> key;
        std::getline(iss, value);
        value = trim(value);

        if (key == "ip") config_.ip = value;
        else if (key == "port") config_.port = static_cast<uint16_t>(std::stoi(value));
        else if (key == "thread_num") config_.threadNum = std::stoi(value);
        else if (key == "task_num") config_.taskNum = std::stoi(value);
        else if (key == "video_path") config_.videoPath = value;
        else if (key == "log_file") config_.logFile = value;
        else if (key == "db_host") config_.dbHost = value;
        else if (key == "db_port") config_.dbPort = static_cast<uint16_t>(std::stoi(value));
        else if (key == "db_user") config_.dbUser = value;
        else if (key == "db_password") config_.dbPassword = value;
        else if (key == "db_name") config_.dbName = value;
        else if (key == "camera_secret") config_.cameraSecret = value;
        else if (key == "ffmpeg_bin") config_.ffmpegBin = value;
        else if (key == "record_segment_seconds") config_.recordSegmentSeconds = std::stoi(value);
        else if (key == "record_max_seconds") config_.recordMaxSeconds = std::stoi(value);
    }
    return true;
}
