#ifndef SMARTHOME_PROTOCOL_H
#define SMARTHOME_PROTOCOL_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

enum MessageType : uint32_t {
    MSG_REGISTER_REQ = 1,
    MSG_REGISTER_RESP = 2,
    MSG_LOGIN_REQ = 3,
    MSG_LOGIN_RESP = 4,
    MSG_USER_EXISTS_REQ = 5,
    MSG_USER_EXISTS_RESP = 6,
    MSG_CAMERA_LIST_REQ = 10,
    MSG_CAMERA_LIST_RESP = 11,
    MSG_PTZ_CONTROL_REQ = 12,
    MSG_PTZ_CONTROL_RESP = 13,
    MSG_RECORD_LIST_REQ = 20,
    MSG_RECORD_LIST_RESP = 21,
    MSG_RECORD_START_REQ = 22,
    MSG_RECORD_START_RESP = 23,
    MSG_RECORD_STOP_REQ = 24,
    MSG_RECORD_STOP_RESP = 25,
    MSG_RECORD_PLAY_REQ = 26,
    MSG_RECORD_PLAY_RESP = 27,
    MSG_KITCHEN_REPORT_REQ = 30,
    MSG_KITCHEN_REPORT_RESP = 31,
    MSG_KITCHEN_STATUS_REQ = 32,
    MSG_KITCHEN_STATUS_RESP = 33,
    MSG_LOG_QUERY_REQ = 40,
    MSG_LOG_QUERY_RESP = 41,
    MSG_HTTP_FORWARD_REQ = 50,
    MSG_HTTP_FORWARD_RESP = 51,
    MSG_HEARTBEAT_REQ = 90,
    MSG_HEARTBEAT_RESP = 91,
    MSG_ERROR_RESP = 999
};

struct Packet {
    uint32_t type = 0;
    std::string value;
};

using Fields = std::map<std::string, std::string>;

class Protocol {
public:
    static std::string encode(uint32_t type, const std::string &value);
    static bool decodeHeader(const char *data, uint32_t &type, uint32_t &length);
    static uint32_t hostToNetwork(uint32_t value);
    static uint32_t networkToHost(uint32_t value);
};

std::string encodeFields(const Fields &fields);
Fields decodeFields(const std::string &body);
std::string urlEncode(const std::string &value);
std::string urlDecode(const std::string &value);
std::string messageTypeName(uint32_t type);

#endif
