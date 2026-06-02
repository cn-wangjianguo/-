#include "Database.h"
#include "Logger.h"

Database::Database() : mysql_(mysql_init(nullptr)) {}

Database::~Database() {
    if (mysql_) {
        mysql_close(mysql_);
    }
}

bool Database::connect(const ServerConfig &config) {
    if (!mysql_) {
        lastError_ = "mysql_init failed";
        return false;
    }
    mysql_options(mysql_, MYSQL_SET_CHARSET_NAME, "utf8mb4");
    MYSQL *ok = mysql_real_connect(mysql_, config.dbHost.c_str(), config.dbUser.c_str(),
                                   config.dbPassword.c_str(), config.dbName.c_str(),
                                   config.dbPort, nullptr, 0);
    if (!ok) {
        lastError_ = mysql_error(mysql_);
        return false;
    }
    LOG_INFO("connected to mysql " << config.dbHost << ":" << config.dbPort << "/" << config.dbName);
    return true;
}

bool Database::execute(const std::string &sql) {
    if (mysql_query(mysql_, sql.c_str()) != 0) {
        lastError_ = mysql_error(mysql_);
        LOG_ERROR("mysql execute failed: " << lastError_ << ", sql=" << sql);
        return false;
    }
    return true;
}

std::vector<Row> Database::query(const std::string &sql) {
    std::vector<Row> rows;
    if (mysql_query(mysql_, sql.c_str()) != 0) {
        lastError_ = mysql_error(mysql_);
        LOG_ERROR("mysql query failed: " << lastError_ << ", sql=" << sql);
        return rows;
    }

    MYSQL_RES *res = mysql_store_result(mysql_);
    if (!res) {
        return rows;
    }
    int fieldCount = mysql_num_fields(res);
    MYSQL_FIELD *fields = mysql_fetch_fields(res);
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        unsigned long *lengths = mysql_fetch_lengths(res);
        Row item;
        for (int i = 0; i < fieldCount; ++i) {
            item[fields[i].name] = row[i] ? std::string(row[i], lengths[i]) : "";
        }
        rows.push_back(item);
    }
    mysql_free_result(res);
    return rows;
}

std::string Database::escape(const std::string &value) {
    std::string out;
    out.resize(value.size() * 2 + 1);
    unsigned long len = mysql_real_escape_string(mysql_, &out[0], value.c_str(), value.size());
    out.resize(len);
    return out;
}

unsigned long long Database::lastInsertId() const {
    return mysql_insert_id(mysql_);
}
