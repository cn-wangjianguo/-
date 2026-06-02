#ifndef SMARTHOME_SERVICES_H
#define SMARTHOME_SERVICES_H

#include "Config.h"
#include "Database.h"
#include "HttpClient.h"
#include "Protocol.h"

#include <map>
#include <mutex>
#include <string>

class Services {
public:
    Services(Database &db, const ServerConfig &config);

    Packet handle(uint32_t type, const std::string &body, const std::string &clientIp);

private:
    Packet response(uint32_t type, const Fields &fields);
    Packet error(const std::string &message);

    Packet registerUser(const Fields &fields, const std::string &clientIp);
    Packet login(const Fields &fields, const std::string &clientIp);
    Packet userExists(const Fields &fields, const std::string &clientIp);
    Packet cameraList(const Fields &fields, const std::string &clientIp);
    Packet ptzControl(const Fields &fields, const std::string &clientIp);
    Packet recordList(const Fields &fields, const std::string &clientIp);
    Packet recordStart(const Fields &fields, const std::string &clientIp);
    Packet recordStop(const Fields &fields, const std::string &clientIp);
    Packet kitchenReport(const Fields &fields, const std::string &clientIp);
    Packet kitchenStatus(const Fields &fields, const std::string &clientIp);
    Packet logQuery(const Fields &fields, const std::string &clientIp);
    Packet httpForward(const Fields &fields, const std::string &clientIp);

    bool verifyToken(const std::string &token, int &userId, std::string &username);
    void logOperation(int userId, const std::string &username, const std::string &action,
                      const std::string &detail, const std::string &clientIp);
    Row getCamera(int cameraId);
    std::string camerasAsText(const std::vector<Row> &rows);
    std::string recordsAsText(const std::vector<Row> &rows);
    std::string kitchenAsText(const std::vector<Row> &rows);
    std::string logsAsText(const std::vector<Row> &rows);

    Database &db_;
    ServerConfig config_;
    HttpClient http_;
    std::mutex recorderMutex_;
    std::map<int, int> recorderStatus_;
};

#endif
