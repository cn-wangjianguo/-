#ifndef API_CLIENT_H
#define API_CLIENT_H

#include "Protocol.h"

#include <QObject>
#include <QTcpSocket>

class ApiClient : public QObject
{
    Q_OBJECT

public:
    explicit ApiClient(QObject *parent = nullptr);

    void setServer(const QString &host, quint16 port);
    QString host() const { return host_; }
    quint16 port() const { return port_; }

    bool request(quint32 type, const QMap<QString, QString> &fields,
                 Packet &packet, QString &error, int timeoutMs = 6000);

private:
    bool readExact(QTcpSocket &socket, char *buffer, qint64 size, int timeoutMs, QString &error);

    QString host_ = "127.0.0.1";
    quint16 port_ = 8000;
};

#endif
