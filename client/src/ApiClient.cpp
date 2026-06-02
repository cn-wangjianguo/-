#include "ApiClient.h"

#include <QElapsedTimer>
#include <QNetworkProxy>

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
{
}

void ApiClient::setServer(const QString &host, quint16 port)
{
    host_ = host;
    port_ = port;
}

bool ApiClient::request(quint32 type, const QMap<QString, QString> &fields,
                        Packet &packet, QString &error, int timeoutMs)
{
    const int maxConnectAttempts = 2;
    for (int attempt = 1; attempt <= maxConnectAttempts; ++attempt) {
        QTcpSocket socket;
        socket.setProxy(QNetworkProxy::NoProxy);
        QElapsedTimer timer;
        timer.start();
        socket.connectToHost(host_, port_);
        if (!socket.waitForConnected(timeoutMs)) {
            error = QString("connect to %1:%2 failed after %3 ms (attempt %4/%5): %6")
                        .arg(host_)
                        .arg(port_)
                        .arg(timer.elapsed())
                        .arg(attempt)
                        .arg(maxConnectAttempts)
                        .arg(socket.errorString());
            if (attempt < maxConnectAttempts) {
                continue;
            }
            return false;
        }

        QByteArray encoded = encodePacket(type, encodeFields(fields));
        if (socket.write(encoded) != encoded.size() || !socket.waitForBytesWritten(timeoutMs)) {
            error = QString("send to %1:%2 failed after %3 ms: %4")
                        .arg(host_)
                        .arg(port_)
                        .arg(timer.elapsed())
                        .arg(socket.errorString());
            return false;
        }

        char header[8];
        if (!readExact(socket, header, 8, timeoutMs, error)) {
            error = QString("wait response from %1:%2 failed after %3 ms: %4")
                        .arg(host_)
                        .arg(port_)
                        .arg(timer.elapsed())
                        .arg(error);
            return false;
        }
        quint32 netType = 0;
        quint32 netLength = 0;
        memcpy(&netType, header, 4);
        memcpy(&netLength, header + 4, 4);
        packet.type = networkToHost(netType);
        quint32 length = networkToHost(netLength);
        if (length > 16 * 1024 * 1024) {
            error = "server returned an oversized packet";
            return false;
        }
        packet.value.resize(static_cast<int>(length));
        if (length > 0 && !readExact(socket, packet.value.data(), length, timeoutMs, error)) {
            error = QString("read body from %1:%2 failed after %3 ms: %4")
                        .arg(host_)
                        .arg(port_)
                        .arg(timer.elapsed())
                        .arg(error);
            return false;
        }
        socket.disconnectFromHost();
        return true;
    }
    return false;
}

bool ApiClient::readExact(QTcpSocket &socket, char *buffer, qint64 size, int timeoutMs, QString &error)
{
    qint64 done = 0;
    while (done < size) {
        if (socket.bytesAvailable() <= 0 && !socket.waitForReadyRead(timeoutMs)) {
            error = socket.errorString().isEmpty() ? "server response timeout" : socket.errorString();
            return false;
        }
        qint64 n = socket.read(buffer + done, size - done);
        if (n <= 0) {
            error = socket.errorString().isEmpty() ? "server closed connection" : socket.errorString();
            return false;
        }
        done += n;
    }
    return true;
}
