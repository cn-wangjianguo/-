#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <QByteArray>
#include <QMap>
#include <QString>

enum MessageType {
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
    quint32 type = 0;
    QByteArray value;
};

quint32 hostToNetwork(quint32 value);
quint32 networkToHost(quint32 value);
QByteArray encodePacket(quint32 type, const QByteArray &value);
QByteArray encodeFields(const QMap<QString, QString> &fields);
QMap<QString, QString> decodeFields(const QByteArray &body);
QString messageName(quint32 type);

#endif
