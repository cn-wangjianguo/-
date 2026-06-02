#include "Logger.h"
#include "Utils.h"

#include <ctime>
#include <iostream>

Logger &Logger::instance() {
    static Logger logger;
    return logger;
}

bool Logger::open(const std::string &filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string::size_type slash = filePath.find_last_of('/');
    if (slash != std::string::npos) {
        ensureDirectory(filePath.substr(0, slash));
    }
    out_.open(filePath.c_str(), std::ios::app);
    return !!out_;
}

void Logger::log(Level level, const std::string &message) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ostringstream line;
    line << "[" << nowDateTime() << "] [" << levelName(level) << "] " << message;
    if (console_) {
        std::cout << line.str() << std::endl;
    }
    if (out_) {
        out_ << line.str() << std::endl;
        out_.flush();
    }
}

std::string Logger::levelName(Level level) const {
    switch (level) {
    case DEBUG: return "DEBUG";
    case INFO: return "INFO";
    case WARN: return "WARN";
    case ERROR: return "ERROR";
    }
    return "INFO";
}
