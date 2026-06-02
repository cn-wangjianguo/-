#include "Protocol.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <iomanip>
#include <sstream>

uint32_t Protocol::hostToNetwork(uint32_t value) {
    return ((value & 0x000000FFu) << 24) |
           ((value & 0x0000FF00u) << 8) |
           ((value & 0x00FF0000u) >> 8) |
           ((value & 0xFF000000u) >> 24);
}

uint32_t Protocol::networkToHost(uint32_t value) {
    return hostToNetwork(value);
}

std::string Protocol::encode(uint32_t type, const std::string &value) {
    std::string out;
    out.resize(8 + value.size());
    uint32_t netType = hostToNetwork(type);
    uint32_t netLen = hostToNetwork(static_cast<uint32_t>(value.size()));
    std::memcpy(&out[0], &netType, 4);
    std::memcpy(&out[4], &netLen, 4);
    if (!value.empty()) {
        std::memcpy(&out[8], value.data(), value.size());
    }
    return out;
}

bool Protocol::decodeHeader(const char *data, uint32_t &type, uint32_t &length) {
    uint32_t netType = 0;
    uint32_t netLength = 0;
    std::memcpy(&netType, data, 4);
    std::memcpy(&netLength, data + 4, 4);
    type = networkToHost(netType);
    length = networkToHost(netLength);
    return length <= (16u * 1024u * 1024u);
}

std::string urlEncode(const std::string &value) {
    std::ostringstream escaped;
    escaped << std::hex << std::uppercase;
    for (unsigned char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else {
            escaped << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(c);
        }
    }
    return escaped.str();
}

static int fromHex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

std::string urlDecode(const std::string &value) {
    std::string out;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            int hi = fromHex(value[i + 1]);
            int lo = fromHex(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
            } else {
                out.push_back(value[i]);
            }
        } else if (value[i] == '+') {
            out.push_back(' ');
        } else {
            out.push_back(value[i]);
        }
    }
    return out;
}

std::string encodeFields(const Fields &fields) {
    std::string body;
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        if (it != fields.begin()) {
            body.push_back('&');
        }
        body += urlEncode(it->first);
        body.push_back('=');
        body += urlEncode(it->second);
    }
    return body;
}

Fields decodeFields(const std::string &body) {
    Fields fields;
    size_t start = 0;
    while (start <= body.size()) {
        size_t amp = body.find('&', start);
        std::string pair = body.substr(start, amp == std::string::npos ? std::string::npos : amp - start);
        if (!pair.empty()) {
            size_t eq = pair.find('=');
            if (eq == std::string::npos) {
                fields[urlDecode(pair)] = "";
            } else {
                fields[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
            }
        }
        if (amp == std::string::npos) {
            break;
        }
        start = amp + 1;
    }
    return fields;
}

std::string messageTypeName(uint32_t type) {
    switch (type) {
    case MSG_REGISTER_REQ: return "REGISTER_REQ";
    case MSG_REGISTER_RESP: return "REGISTER_RESP";
    case MSG_LOGIN_REQ: return "LOGIN_REQ";
    case MSG_LOGIN_RESP: return "LOGIN_RESP";
    case MSG_USER_EXISTS_REQ: return "USER_EXISTS_REQ";
    case MSG_USER_EXISTS_RESP: return "USER_EXISTS_RESP";
    case MSG_CAMERA_LIST_REQ: return "CAMERA_LIST_REQ";
    case MSG_CAMERA_LIST_RESP: return "CAMERA_LIST_RESP";
    case MSG_PTZ_CONTROL_REQ: return "PTZ_CONTROL_REQ";
    case MSG_PTZ_CONTROL_RESP: return "PTZ_CONTROL_RESP";
    case MSG_RECORD_LIST_REQ: return "RECORD_LIST_REQ";
    case MSG_RECORD_LIST_RESP: return "RECORD_LIST_RESP";
    case MSG_RECORD_START_REQ: return "RECORD_START_REQ";
    case MSG_RECORD_START_RESP: return "RECORD_START_RESP";
    case MSG_RECORD_STOP_REQ: return "RECORD_STOP_REQ";
    case MSG_RECORD_STOP_RESP: return "RECORD_STOP_RESP";
    case MSG_KITCHEN_REPORT_REQ: return "KITCHEN_REPORT_REQ";
    case MSG_KITCHEN_REPORT_RESP: return "KITCHEN_REPORT_RESP";
    case MSG_KITCHEN_STATUS_REQ: return "KITCHEN_STATUS_REQ";
    case MSG_KITCHEN_STATUS_RESP: return "KITCHEN_STATUS_RESP";
    case MSG_LOG_QUERY_REQ: return "LOG_QUERY_REQ";
    case MSG_LOG_QUERY_RESP: return "LOG_QUERY_RESP";
    case MSG_HTTP_FORWARD_REQ: return "HTTP_FORWARD_REQ";
    case MSG_HTTP_FORWARD_RESP: return "HTTP_FORWARD_RESP";
    case MSG_HEARTBEAT_REQ: return "HEARTBEAT_REQ";
    case MSG_HEARTBEAT_RESP: return "HEARTBEAT_RESP";
    default: return "UNKNOWN";
    }
}
