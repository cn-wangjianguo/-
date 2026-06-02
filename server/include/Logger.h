#ifndef SMARTHOME_LOGGER_H
#define SMARTHOME_LOGGER_H

#include <fstream>
#include <mutex>
#include <sstream>
#include <string>

class Logger {
public:
    enum Level {
        DEBUG,
        INFO,
        WARN,
        ERROR
    };

    static Logger &instance();

    bool open(const std::string &filePath);
    void setConsole(bool enabled) { console_ = enabled; }
    void log(Level level, const std::string &message);

private:
    Logger() = default;
    std::string levelName(Level level) const;

    std::mutex mutex_;
    std::ofstream out_;
    bool console_ = true;
};

#define LOG_DEBUG(msg) do { std::ostringstream os__; os__ << msg; Logger::instance().log(Logger::DEBUG, os__.str()); } while (0)
#define LOG_INFO(msg) do { std::ostringstream os__; os__ << msg; Logger::instance().log(Logger::INFO, os__.str()); } while (0)
#define LOG_WARN(msg) do { std::ostringstream os__; os__ << msg; Logger::instance().log(Logger::WARN, os__.str()); } while (0)
#define LOG_ERROR(msg) do { std::ostringstream os__; os__ << msg; Logger::instance().log(Logger::ERROR, os__.str()); } while (0)

#endif
