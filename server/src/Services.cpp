#include "Services.h"

#include "Logger.h"
#include "Utils.h"

#include <cstdlib>
#include <sstream>

namespace {

std::string getField(const Fields &fields, const std::string &key, const std::string &fallback = "") {
    Fields::const_iterator it = fields.find(key);
    return it == fields.end() ? fallback : it->second;
}

std::string sqlValue(Database &db, const std::string &value) {
    return "'" + db.escape(value) + "'";
}

int toInt(const std::string &value, int fallback = 0) {
    if (value.empty()) {
        return fallback;
    }
    try {
        return std::stoi(value);
    } catch (...) {
        return fallback;
    }
}

std::string sqlNumberOrNull(const std::string &value) {
    if (value.empty()) {
        return "NULL";
    }
    return value;
}

} // namespace

Services::Services(Database &db, const ServerConfig &config)
    : db_(db), config_(config) {}

Packet Services::handle(uint32_t type, const std::string &body, const std::string &clientIp) {
    Fields fields = decodeFields(body);
    LOG_INFO("request " << messageTypeName(type) << " from " << clientIp);

    switch (type) {
    case MSG_REGISTER_REQ: return registerUser(fields, clientIp);
    case MSG_LOGIN_REQ: return login(fields, clientIp);
    case MSG_USER_EXISTS_REQ: return userExists(fields, clientIp);
    case MSG_CAMERA_LIST_REQ: return cameraList(fields, clientIp);
    case MSG_PTZ_CONTROL_REQ: return ptzControl(fields, clientIp);
    case MSG_RECORD_LIST_REQ: return recordList(fields, clientIp);
    case MSG_RECORD_START_REQ: return recordStart(fields, clientIp);
    case MSG_RECORD_STOP_REQ: return recordStop(fields, clientIp);
    case MSG_KITCHEN_REPORT_REQ: return kitchenReport(fields, clientIp);
    case MSG_KITCHEN_STATUS_REQ: return kitchenStatus(fields, clientIp);
    case MSG_LOG_QUERY_REQ: return logQuery(fields, clientIp);
    case MSG_HTTP_FORWARD_REQ: return httpForward(fields, clientIp);
    case MSG_HEARTBEAT_REQ:
        return response(MSG_HEARTBEAT_RESP, {{"code", "0"}, {"message", "pong"}, {"server_time", nowDateTime()}});
    default:
        return error("unknown message type: " + std::to_string(type));
    }
}

Packet Services::response(uint32_t type, const Fields &fields) {
    Packet packet;
    packet.type = type;
    packet.value = encodeFields(fields);
    return packet;
}

Packet Services::error(const std::string &message) {
    return response(MSG_ERROR_RESP, {{"code", "-1"}, {"message", message}});
}

Packet Services::registerUser(const Fields &fields, const std::string &clientIp) {
    std::string username = trim(getField(fields, "username"));
    std::string password = getField(fields, "password");
    if (username.empty() || password.empty()) {
        return response(MSG_REGISTER_RESP, {{"code", "1"}, {"message", "用户名和密码不能为空"}});
    }
    if (username.size() > 32) {
        return response(MSG_REGISTER_RESP, {{"code", "2"}, {"message", "用户名过长"}});
    }

    std::vector<Row> exists = db_.query("SELECT id FROM users WHERE name=" + sqlValue(db_, username) + " LIMIT 1");
    if (!exists.empty()) {
        return response(MSG_REGISTER_RESP, {{"code", "3"}, {"message", "用户名已存在"}});
    }

    std::string setting = "$1$" + randomSalt(8) + "$";
    std::string encrypted = cryptPassword(password, setting);
    if (encrypted.empty()) {
        return response(MSG_REGISTER_RESP, {{"code", "4"}, {"message", "密码加密失败"}});
    }

    std::string sql = "INSERT INTO users(name, setting, encrypt) VALUES(" +
        sqlValue(db_, username) + "," + sqlValue(db_, setting) + "," + sqlValue(db_, encrypted) + ")";
    if (!db_.execute(sql)) {
        return response(MSG_REGISTER_RESP, {{"code", "5"}, {"message", db_.lastError()}});
    }

    logOperation(static_cast<int>(db_.lastInsertId()), username, "register", "用户注册成功", clientIp);
    return response(MSG_REGISTER_RESP, {{"code", "0"}, {"message", "注册成功"}});
}

Packet Services::login(const Fields &fields, const std::string &clientIp) {
    std::string username = trim(getField(fields, "username"));
    std::string password = getField(fields, "password");
    if (username.empty() || password.empty()) {
        return response(MSG_LOGIN_RESP, {{"code", "1"}, {"message", "用户名和密码不能为空"}});
    }

    std::vector<Row> rows = db_.query("SELECT id,name,setting,encrypt,status FROM users WHERE name=" +
                                      sqlValue(db_, username) + " LIMIT 1");
    if (rows.empty()) {
        return response(MSG_LOGIN_RESP, {{"code", "2"}, {"message", "用户不存在"}});
    }
    Row user = rows[0];
    if (user["status"] == "0") {
        return response(MSG_LOGIN_RESP, {{"code", "3"}, {"message", "账号已禁用"}});
    }
    std::string encrypted = cryptPassword(password, user["setting"]);
    if (encrypted != user["encrypt"]) {
        logOperation(toInt(user["id"]), username, "login_fail", "密码错误", clientIp);
        return response(MSG_LOGIN_RESP, {{"code", "4"}, {"message", "密码错误"}});
    }

    std::string token = makeToken(username);
    db_.execute("UPDATE users SET last_login_at=NOW() WHERE id=" + user["id"]);
    db_.execute("INSERT INTO user_sessions(token,user_id,username,expires_at) VALUES(" +
                sqlValue(db_, token) + "," + user["id"] + "," + sqlValue(db_, username) +
                ",DATE_ADD(NOW(), INTERVAL 8 HOUR))");
    logOperation(toInt(user["id"]), username, "login", "用户登录成功", clientIp);
    return response(MSG_LOGIN_RESP, {{"code", "0"}, {"message", "登录成功"}, {"token", token},
                                    {"user_id", user["id"]}, {"username", username}});
}

Packet Services::userExists(const Fields &fields, const std::string &clientIp) {
    (void)clientIp;
    std::string username = trim(getField(fields, "username"));
    if (username.empty()) {
        return response(MSG_USER_EXISTS_RESP, {{"code", "1"}, {"message", "用户名不能为空"}, {"exists", "0"}});
    }
    std::vector<Row> rows = db_.query("SELECT id FROM users WHERE name=" + sqlValue(db_, username) + " LIMIT 1");
    if (rows.empty()) {
        return response(MSG_USER_EXISTS_RESP, {{"code", "0"}, {"message", "用户名不存在"}, {"exists", "0"}});
    }
    return response(MSG_USER_EXISTS_RESP, {{"code", "0"}, {"message", "用户名存在"}, {"exists", "1"}});
}

Packet Services::cameraList(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_CAMERA_LIST_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }

    std::vector<Row> rows = db_.query("SELECT id,type,serial_no,name,channels,ip,rtsp,rtmp,http_base "
                                      "FROM cameras ORDER BY id ASC");
    logOperation(userId, username, "camera_list", "查看摄像头列表", clientIp);
    return response(MSG_CAMERA_LIST_RESP, {{"code", "0"}, {"message", "ok"}, {"data", camerasAsText(rows)}});
}

Packet Services::ptzControl(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_PTZ_CONTROL_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }

    int cameraId = toInt(getField(fields, "camera_id"), 1);
    int channelId = toInt(getField(fields, "channel_id", getField(fields, "channel")), 1);
    int speed = toInt(getField(fields, "speed"), 69);
    std::string direction = getField(fields, "direction", "s");
    Row camera = getCamera(cameraId);
    if (camera.empty()) {
        return response(MSG_PTZ_CONTROL_RESP, {{"code", "1"}, {"message", "摄像头不存在"}});
    }
    std::string base = camera["http_base"].empty() ? ("http://" + camera["ip"]) : camera["http_base"];
    std::string path = getField(fields, "path", "/xsw/api/ptz/control");
    std::map<std::string, std::string> params;
    params["channelId"] = std::to_string(channelId);
    params["speed"] = std::to_string(speed);
    params["t"] = std::to_string(std::time(nullptr));
    params["value"] = direction;
    std::string url = base + path + "?" + buildSignedQuery(params, config_.cameraSecret);
    HttpResponse http = http_.get(url, 2);

    std::ostringstream detail;
    detail << "camera=" << cameraId << ", direction=" << direction << ", http=" << http.status;
    logOperation(userId, username, "ptz", detail.str(), clientIp);
    if (!http.error.empty()) {
        return response(MSG_PTZ_CONTROL_RESP, {{"code", "2"}, {"message", http.error}, {"url", url}});
    }
    return response(MSG_PTZ_CONTROL_RESP, {{"code", "0"}, {"message", "云台命令已转发"},
                                          {"url", url}, {"http_status", std::to_string(http.status)},
                                          {"body", http.body.substr(0, 4096)}});
}

Packet Services::recordList(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_RECORD_LIST_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }

    int cameraId = toInt(getField(fields, "camera_id"), 0);
    int channel = toInt(getField(fields, "channel"), 0);
    std::string begin = getField(fields, "begin");
    std::string end = getField(fields, "end");

    std::ostringstream sql;
    sql << "SELECT r.id,r.name,r.start_time,r.end_time,r.camera_id,r.channel,r.file_path,r.playback_url,r.file_size,"
        << "c.name AS camera_name FROM recordings r JOIN cameras c ON r.camera_id=c.id WHERE 1=1";
    if (cameraId > 0) sql << " AND r.camera_id=" << cameraId;
    if (channel >= 0) sql << " AND r.channel=" << channel;
    if (!begin.empty()) sql << " AND r.end_time>=" << sqlValue(db_, begin);
    if (!end.empty()) sql << " AND r.start_time<=" << sqlValue(db_, end);
    sql << " ORDER BY r.start_time DESC LIMIT 200";

    std::vector<Row> rows = db_.query(sql.str());
    logOperation(userId, username, "record_list", "查询录像列表", clientIp);
    return response(MSG_RECORD_LIST_RESP, {{"code", "0"}, {"message", "ok"}, {"data", recordsAsText(rows)}});
}

Packet Services::recordStart(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_RECORD_START_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }
    int cameraId = toInt(getField(fields, "camera_id"), 1);
    int channel = toInt(getField(fields, "channel"), 0);
    Row camera = getCamera(cameraId);
    if (camera.empty()) {
        return response(MSG_RECORD_START_RESP, {{"code", "1"}, {"message", "摄像头不存在"}});
    }

    std::string dir = config_.videoPath + "/camera_" + std::to_string(cameraId);
    ensureDirectory(dir);
    std::string name = "camera_" + std::to_string(cameraId) + "_ch_" + std::to_string(channel) + "_" + compactDateTime() + ".ts";
    std::string file = dir + "/" + name;
    int seconds = toInt(getField(fields, "seconds"), config_.recordMaxSeconds);
    if (seconds <= 0 || seconds > config_.recordMaxSeconds) {
        seconds = config_.recordMaxSeconds;
    }

    std::string url = camera["rtsp"];
    if (!getField(fields, "url").empty()) {
        url = getField(fields, "url");
    }
    std::ostringstream command;
    command << "nohup " << shellQuote(config_.ffmpegBin)
            << " -y -rtsp_transport tcp -i " << shellQuote(url)
            << " -t " << seconds
            << " -c copy -f mpegts " << shellQuote(file)
            << " >/dev/null 2>&1 &";
    int rc = std::system(command.str().c_str());

    std::ostringstream sql;
    sql << "INSERT INTO recordings(name,start_time,end_time,camera_id,channel,file_path,playback_url,file_size) VALUES("
        << sqlValue(db_, name) << ",NOW(),DATE_ADD(NOW(), INTERVAL " << seconds << " SECOND),"
        << cameraId << "," << channel << "," << sqlValue(db_, file) << "," << sqlValue(db_, file) << ",0)";
    db_.execute(sql.str());
    unsigned long long recordId = db_.lastInsertId();

    logOperation(userId, username, "record_start", "启动录像 camera=" + std::to_string(cameraId), clientIp);
    return response(MSG_RECORD_START_RESP, {{"code", rc == 0 ? "0" : "2"},
                                           {"message", rc == 0 ? "录像进程已启动" : "ffmpeg 启动命令返回异常"},
                                           {"record_id", std::to_string(recordId)}, {"file_path", file},
                                           {"command", command.str()}});
}

Packet Services::recordStop(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_RECORD_STOP_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }
    std::string pattern = config_.videoPath + "/camera_" + getField(fields, "camera_id", "");
    std::string command = "pkill -f " + shellQuote(pattern);
    int rc = std::system(command.c_str());
    logOperation(userId, username, "record_stop", "停止录像 pattern=" + pattern, clientIp);
    return response(MSG_RECORD_STOP_RESP, {{"code", rc == 0 ? "0" : "1"},
                                          {"message", rc == 0 ? "停止命令已发送" : "未找到匹配录像进程"}});
}

Packet Services::kitchenReport(const Fields &fields, const std::string &clientIp) {
    std::string deviceId = getField(fields, "device_id", "kitchen-001");
    std::string deviceName = getField(fields, "device_name", "厨房环境传感器");
    std::string status = getField(fields, "status", "normal");

    std::ostringstream sql;
    sql << "INSERT INTO kitchen_sensors(device_id,device_name,temperature,humidity,smoke,gas,flame,water_level,status) VALUES("
        << sqlValue(db_, deviceId) << "," << sqlValue(db_, deviceName) << ","
        << sqlNumberOrNull(getField(fields, "temperature")) << ","
        << sqlNumberOrNull(getField(fields, "humidity")) << ","
        << sqlNumberOrNull(getField(fields, "smoke")) << ","
        << sqlNumberOrNull(getField(fields, "gas")) << ","
        << toInt(getField(fields, "flame"), 0) << ","
        << sqlNumberOrNull(getField(fields, "water_level")) << ","
        << sqlValue(db_, status) << ")";
    if (!db_.execute(sql.str())) {
        return response(MSG_KITCHEN_REPORT_RESP, {{"code", "1"}, {"message", db_.lastError()}});
    }
    logOperation(0, "", "kitchen_report", "传感器上报 device=" + deviceId, clientIp);
    return response(MSG_KITCHEN_REPORT_RESP, {{"code", "0"}, {"message", "传感器数据已保存"}});
}

Packet Services::kitchenStatus(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_KITCHEN_STATUS_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }
    std::vector<Row> rows = db_.query(
        "SELECT ks.* FROM kitchen_sensors ks "
        "JOIN (SELECT device_id, MAX(reported_at) AS max_time FROM kitchen_sensors GROUP BY device_id) latest "
        "ON ks.device_id=latest.device_id AND ks.reported_at=latest.max_time "
        "ORDER BY ks.device_id ASC");
    logOperation(userId, username, "kitchen_status", "查看智慧厨房状态", clientIp);
    return response(MSG_KITCHEN_STATUS_RESP, {{"code", "0"}, {"message", "ok"}, {"data", kitchenAsText(rows)}});
}

Packet Services::logQuery(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_LOG_QUERY_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }
    int limit = toInt(getField(fields, "limit"), 100);
    if (limit < 1 || limit > 500) {
        limit = 100;
    }
    std::vector<Row> rows = db_.query("SELECT id,username,action,detail,client_ip,created_at "
                                      "FROM operation_logs ORDER BY id DESC LIMIT " + std::to_string(limit));
    logOperation(userId, username, "log_query", "查看操作日志", clientIp);
    return response(MSG_LOG_QUERY_RESP, {{"code", "0"}, {"message", "ok"}, {"data", logsAsText(rows)}});
}

Packet Services::httpForward(const Fields &fields, const std::string &clientIp) {
    int userId = 0;
    std::string username;
    if (!verifyToken(getField(fields, "token"), userId, username)) {
        return response(MSG_HTTP_FORWARD_RESP, {{"code", "401"}, {"message", "未登录或 token 无效"}});
    }
    std::string url = getField(fields, "url");
    if (url.empty()) {
        int cameraId = toInt(getField(fields, "camera_id"), 1);
        Row camera = getCamera(cameraId);
        if (camera.empty()) {
            return response(MSG_HTTP_FORWARD_RESP, {{"code", "1"}, {"message", "摄像头不存在"}});
        }
        std::string base = camera["http_base"].empty() ? ("http://" + camera["ip"]) : camera["http_base"];
        url = base + getField(fields, "path", "/");
    }
    HttpResponse http = http_.get(url, 10);
    logOperation(userId, username, "http_forward", "转发 HTTP " + url, clientIp);
    if (!http.error.empty()) {
        return response(MSG_HTTP_FORWARD_RESP, {{"code", "2"}, {"message", http.error}, {"url", url}});
    }
    return response(MSG_HTTP_FORWARD_RESP, {{"code", "0"}, {"message", "ok"}, {"url", url},
                                           {"http_status", std::to_string(http.status)},
                                           {"body", http.body.substr(0, 1024 * 1024)}});
}

bool Services::verifyToken(const std::string &token, int &userId, std::string &username) {
    if (token.empty()) {
        return false;
    }
    std::vector<Row> rows = db_.query("SELECT user_id,username FROM user_sessions WHERE token=" +
                                      sqlValue(db_, token) + " AND expires_at>NOW() LIMIT 1");
    if (rows.empty()) {
        return false;
    }
    userId = toInt(rows[0]["user_id"]);
    username = rows[0]["username"];
    return userId > 0;
}

void Services::logOperation(int userId, const std::string &username, const std::string &action,
                            const std::string &detail, const std::string &clientIp) {
    std::ostringstream sql;
    sql << "INSERT INTO operation_logs(user_id,username,action,detail,client_ip) VALUES(";
    if (userId > 0) {
        sql << userId;
    } else {
        sql << "NULL";
    }
    sql << "," << sqlValue(db_, username) << "," << sqlValue(db_, action)
        << "," << sqlValue(db_, detail) << "," << sqlValue(db_, clientIp) << ")";
    db_.execute(sql.str());
}

Row Services::getCamera(int cameraId) {
    std::vector<Row> rows = db_.query("SELECT * FROM cameras WHERE id=" + std::to_string(cameraId) + " LIMIT 1");
    return rows.empty() ? Row() : rows[0];
}

std::string Services::camerasAsText(const std::vector<Row> &rows) {
    std::ostringstream os;
    for (const Row &row : rows) {
        os << row.at("id") << "|" << row.at("type") << "|" << row.at("serial_no") << "|"
           << row.at("name") << "|" << row.at("channels") << "|" << row.at("ip") << "|"
           << row.at("rtsp") << "|" << row.at("rtmp") << "|" << row.at("http_base") << "\n";
    }
    return os.str();
}

std::string Services::recordsAsText(const std::vector<Row> &rows) {
    std::ostringstream os;
    for (const Row &row : rows) {
        os << row.at("id") << "|" << row.at("name") << "|" << row.at("camera_name") << "|"
           << row.at("camera_id") << "|" << row.at("channel") << "|" << row.at("start_time") << "|"
           << row.at("end_time") << "|" << row.at("file_path") << "|" << row.at("playback_url") << "|"
           << row.at("file_size") << "\n";
    }
    return os.str();
}

std::string Services::kitchenAsText(const std::vector<Row> &rows) {
    std::ostringstream os;
    for (const Row &row : rows) {
        os << row.at("device_id") << "|" << row.at("device_name") << "|" << row.at("temperature") << "|"
           << row.at("humidity") << "|" << row.at("smoke") << "|" << row.at("gas") << "|"
           << row.at("flame") << "|" << row.at("water_level") << "|" << row.at("status") << "|"
           << row.at("reported_at") << "\n";
    }
    return os.str();
}

std::string Services::logsAsText(const std::vector<Row> &rows) {
    std::ostringstream os;
    for (const Row &row : rows) {
        os << row.at("id") << "|" << row.at("username") << "|" << row.at("action") << "|"
           << row.at("detail") << "|" << row.at("client_ip") << "|" << row.at("created_at") << "\n";
    }
    return os.str();
}
