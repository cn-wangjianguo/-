#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "ApiClient.h"

#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMediaPlayer>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVideoWidget>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(ApiClient *api, const QString &token, const QString &username, QWidget *parent = nullptr);

private slots:
    void refreshCameras();
    void playSelectedCamera();
    void sendPtz();
    void startRecord();
    void stopRecord();
    void refreshRecords();
    void playSelectedRecord();
    void refreshKitchen();
    void submitKitchenDemo();
    void refreshLogs();
    void openExternalPlayer();

private:
    Packet call(quint32 type, QMap<QString, QString> fields, bool *ok = nullptr);
    QString selectedCameraField(int column) const;
    QString selectedCameraHttpBase() const;
    bool shouldUseLocalPtz(const QString &httpBase) const;
    QUrl buildPtzUrl(const QString &httpBase, const QString &direction) const;
    void sendPtzViaCamera(const QString &urlText, const QString &direction);
    void sendPtzViaServer(const QMap<QString, QString> &fields, const QString &direction);
    void setPtzBusy(bool busy);
    void appendConsole(const QString &text);
    QWidget *buildMonitorPage();
    QWidget *buildKitchenPage();
    QWidget *buildLogPage();

    ApiClient *api_;
    QString token_;
    QString username_;

    QTableWidget *cameraTable_;
    QLineEdit *streamEdit_;
    QVideoWidget *videoWidget_;
    QMediaPlayer *player_;
    QPlainTextEdit *console_;
    QTableWidget *recordTable_;
    QTableWidget *kitchenTable_;
    QTableWidget *logTable_;
    QNetworkAccessManager *http_;
    QList<QPushButton *> ptzButtons_;
    int pendingPtz_ = 0;
};

#endif
