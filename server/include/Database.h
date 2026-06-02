#ifndef SMARTHOME_DATABASE_H
#define SMARTHOME_DATABASE_H

#include "Config.h"

#include <map>
#include <mysql/mysql.h>
#include <string>
#include <vector>

using Row = std::map<std::string, std::string>;

class Database {
public:
    Database();
    ~Database();

    bool connect(const ServerConfig &config);
    bool execute(const std::string &sql);
    std::vector<Row> query(const std::string &sql);
    std::string escape(const std::string &value);
    unsigned long long lastInsertId() const;
    const std::string &lastError() const { return lastError_; }

private:
    MYSQL *mysql_;
    std::string lastError_;
};

#endif
