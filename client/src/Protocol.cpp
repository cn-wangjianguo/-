#include "Protocol.h"

#include <QUrl>

quint32 hostToNetwork(quint32 value)
{
    return ((value & 0x000000FFu) << 24) |
           ((value & 0x0000FF00u) << 8) |
           ((value & 0x00FF0000u) >> 8) |
           ((value & 0xFF000000u) >> 24);
}

quint32 networkToHost(quint32 value)
{
    return hostToNetwork(value);
}

QByteArray encodePacket(quint32 type, const QByteArray &value)
{
    QByteArray data;
    data.resize(8 + value.size());
    quint32 netType = hostToNetwork(type);
    quint32 netLength = hostToNetwork(static_cast<quint32>(value.size()));
    memcpy(data.data(), &netType, 4);
    memcpy(data.data() + 4, &netLength, 4);
    if (!value.isEmpty()) {
        memcpy(data.data() + 8, value.constData(), value.size());
    }
    return data;
}

QByteArray encodeFields(const QMap<QString, QString> &fields)
{
    QByteArray body;
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
        if (!body.isEmpty()) {
            body.append('&');
        }
        body.append(QUrl::toPercentEncoding(it.key()));
        body.append('=');
        body.append(QUrl::toPercentEncoding(it.value()));
    }
    return body;
}

QMap<QString, QString> decodeFields(const QByteArray &body)
{
    QMap<QString, QString> fields;
    const QList<QByteArray> pairs = body.split('&');
    for (const QByteArray &pair : pairs) {
        if (pair.isEmpty()) {
            continue;
        }
        int eq = pair.indexOf('=');
        if (eq < 0) {
            fields.insert(QUrl::fromPercentEncoding(pair), QString());
        } else {
            fields.insert(QUrl::fromPercentEncoding(pair.left(eq)),
                          QUrl::fromPercentEncoding(pair.mid(eq + 1)));
        }
    }
    return fields;
}

QString messageName(quint32 type)
{
    switch (type) {
    case MSG_REGISTER_RESP: return "REGISTER_RESP";
    case MSG_LOGIN_RESP: return "LOGIN_RESP";
    case MSG_USER_EXISTS_RESP: return "USER_EXISTS_RESP";
    case MSG_CAMERA_LIST_RESP: return "CAMERA_LIST_RESP";
    case MSG_PTZ_CONTROL_RESP: return "PTZ_CONTROL_RESP";
    case MSG_RECORD_LIST_RESP: return "RECORD_LIST_RESP";
    case MSG_RECORD_START_RESP: return "RECORD_START_RESP";
    case MSG_RECORD_STOP_RESP: return "RECORD_STOP_RESP";
    case MSG_KITCHEN_REPORT_RESP: return "KITCHEN_REPORT_RESP";
    case MSG_KITCHEN_STATUS_RESP: return "KITCHEN_STATUS_RESP";
    case MSG_LOG_QUERY_RESP: return "LOG_QUERY_RESP";
    case MSG_HTTP_FORWARD_RESP: return "HTTP_FORWARD_RESP";
    case MSG_HEARTBEAT_RESP: return "HEARTBEAT_RESP";
    case MSG_ERROR_RESP: return "ERROR_RESP";
    default: return QString("TYPE_%1").arg(type);
    }
}
