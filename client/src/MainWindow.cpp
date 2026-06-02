#include "MainWindow.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHostAddress>
#include <QInputDialog>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrent>

MainWindow::MainWindow(ApiClient *api, const QString &token, const QString &username, QWidget *parent)
    : QMainWindow(parent), api_(api), token_(token), username_(username)
{
    setWindowTitle(QString("智能家居监控系统 - %1").arg(username_));
    resize(1280, 820);

    player_ = new QMediaPlayer(this);
    videoWidget_ = new QVideoWidget(this);
    player_->setVideoOutput(videoWidget_);
    http_ = new QNetworkAccessManager(this);

    QTabWidget *tabs = new QTabWidget(this);
    tabs->addTab(buildMonitorPage(), "监控");
    tabs->addTab(buildKitchenPage(), "智慧厨房");
    tabs->addTab(buildLogPage(), "日志");
    setCentralWidget(tabs);
    statusBar()->showMessage(QString("服务器 %1:%2").arg(api_->host()).arg(api_->port()));

    refreshCameras();
    refreshKitchen();
    refreshLogs();
}

QWidget *MainWindow::buildMonitorPage()
{
    QWidget *page = new QWidget(this);

    cameraTable_ = new QTableWidget(0, 9, this);
    cameraTable_->setHorizontalHeaderLabels({"ID", "类型", "序列号", "名称", "通道", "IP", "RTSP", "RTMP", "HTTP"});
    cameraTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    cameraTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    cameraTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(cameraTable_, &QTableWidget::cellDoubleClicked, this, &MainWindow::playSelectedCamera);

    QPushButton *refreshButton = new QPushButton("刷新摄像头", this);
    QPushButton *playButton = new QPushButton("播放实时流", this);
    QPushButton *externalButton = new QPushButton("外部播放器", this);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshCameras);
    connect(playButton, &QPushButton::clicked, this, &MainWindow::playSelectedCamera);
    connect(externalButton, &QPushButton::clicked, this, &MainWindow::openExternalPlayer);

    streamEdit_ = new QLineEdit(this);
    streamEdit_->setPlaceholderText("RTSP/RTMP/HLS 播放地址");

    QGroupBox *ptzBox = new QGroupBox("云台控制", this);
    QGridLayout *ptzGrid = new QGridLayout(ptzBox);
    const QList<QPair<QString, QString>> dirs = {
        {"lu", "左上"}, {"u", "上"}, {"ru", "右上"},
        {"l", "左"}, {"s", "停"}, {"r", "右"},
        {"ld", "左下"}, {"d", "下"}, {"rd", "右下"}
    };
    for (int i = 0; i < dirs.size(); ++i) {
        QPushButton *button = new QPushButton(dirs[i].second, this);
        button->setProperty("direction", dirs[i].first);
        connect(button, &QPushButton::clicked, this, &MainWindow::sendPtz);
        ptzGrid->addWidget(button, i / 3, i % 3);
        ptzButtons_.append(button);
    }

    recordTable_ = new QTableWidget(0, 10, this);
    recordTable_->setHorizontalHeaderLabels({"ID", "文件", "摄像头", "摄像头ID", "通道", "开始", "结束", "路径", "播放", "大小"});
    recordTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    recordTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    recordTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(recordTable_, &QTableWidget::cellDoubleClicked, this, &MainWindow::playSelectedRecord);

    QPushButton *startRecordButton = new QPushButton("开始录像", this);
    QPushButton *stopRecordButton = new QPushButton("停止录像", this);
    QPushButton *refreshRecordButton = new QPushButton("刷新录像", this);
    QPushButton *playRecordButton = new QPushButton("播放录像", this);
    connect(startRecordButton, &QPushButton::clicked, this, &MainWindow::startRecord);
    connect(stopRecordButton, &QPushButton::clicked, this, &MainWindow::stopRecord);
    connect(refreshRecordButton, &QPushButton::clicked, this, &MainWindow::refreshRecords);
    connect(playRecordButton, &QPushButton::clicked, this, &MainWindow::playSelectedRecord);

    console_ = new QPlainTextEdit(this);
    console_->setReadOnly(true);
    console_->setMaximumHeight(130);

    QHBoxLayout *topButtons = new QHBoxLayout;
    topButtons->addWidget(refreshButton);
    topButtons->addWidget(playButton);
    topButtons->addWidget(externalButton);
    topButtons->addWidget(streamEdit_, 1);

    QHBoxLayout *recordButtons = new QHBoxLayout;
    recordButtons->addWidget(startRecordButton);
    recordButtons->addWidget(stopRecordButton);
    recordButtons->addWidget(refreshRecordButton);
    recordButtons->addWidget(playRecordButton);
    recordButtons->addStretch();

    QVBoxLayout *left = new QVBoxLayout;
    left->addLayout(topButtons);
    left->addWidget(cameraTable_, 2);
    left->addWidget(recordTable_, 2);
    left->addLayout(recordButtons);
    left->addWidget(console_);

    QVBoxLayout *right = new QVBoxLayout;
    right->addWidget(videoWidget_, 1);
    right->addWidget(ptzBox);

    QHBoxLayout *root = new QHBoxLayout(page);
    root->addLayout(left, 3);
    root->addLayout(right, 2);
    return page;
}

QWidget *MainWindow::buildKitchenPage()
{
    QWidget *page = new QWidget(this);
    kitchenTable_ = new QTableWidget(0, 10, this);
    kitchenTable_->setHorizontalHeaderLabels({"设备ID", "设备名", "温度", "湿度", "烟雾", "燃气", "火焰", "水位", "状态", "上报时间"});
    kitchenTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    QPushButton *refreshButton = new QPushButton("刷新状态", this);
    QPushButton *demoButton = new QPushButton("写入模拟数据", this);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshKitchen);
    connect(demoButton, &QPushButton::clicked, this, &MainWindow::submitKitchenDemo);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(refreshButton);
    buttons->addWidget(demoButton);
    buttons->addStretch();

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addLayout(buttons);
    layout->addWidget(kitchenTable_);
    return page;
}

QWidget *MainWindow::buildLogPage()
{
    QWidget *page = new QWidget(this);
    logTable_ = new QTableWidget(0, 6, this);
    logTable_->setHorizontalHeaderLabels({"ID", "用户", "动作", "详情", "客户端IP", "时间"});
    logTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    QPushButton *refreshButton = new QPushButton("刷新日志", this);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshLogs);

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(refreshButton, 0, Qt::AlignLeft);
    layout->addWidget(logTable_);
    return page;
}

Packet MainWindow::call(quint32 type, QMap<QString, QString> fields, bool *ok)
{
    fields["token"] = token_;
    Packet packet;
    QString error;
    bool success = api_->request(type, fields, packet, error);
    if (ok) {
        *ok = success;
    }
    if (!success) {
        appendConsole("网络错误: " + error);
        QMessageBox::warning(this, "网络错误", error);
        return packet;
    }
    QMap<QString, QString> resp = decodeFields(packet.value);
    appendConsole(QString("%1 code=%2 message=%3").arg(messageName(packet.type), resp.value("code"), resp.value("message")));
    return packet;
}

void MainWindow::refreshCameras()
{
    bool ok = false;
    Packet packet = call(MSG_CAMERA_LIST_REQ, {}, &ok);
    if (!ok) {
        return;
    }
    QMap<QString, QString> resp = decodeFields(packet.value);
    QStringList lines = resp.value("data").split('\n', Qt::SkipEmptyParts);
    cameraTable_->setRowCount(lines.size());
    for (int r = 0; r < lines.size(); ++r) {
        QStringList cols = lines[r].split('|');
        for (int c = 0; c < cameraTable_->columnCount(); ++c) {
            cameraTable_->setItem(r, c, new QTableWidgetItem(c < cols.size() ? cols[c] : ""));
        }
    }
    refreshRecords();
}

QString MainWindow::selectedCameraField(int column) const
{
    int row = cameraTable_->currentRow();
    if (row < 0 || !cameraTable_->item(row, column)) {
        return "";
    }
    return cameraTable_->item(row, column)->text();
}

QString MainWindow::selectedCameraHttpBase() const
{
    QString httpBase = selectedCameraField(8).trimmed();
    if (httpBase.isEmpty()) {
        QString ip = selectedCameraField(5).trimmed();
        if (!ip.isEmpty()) {
            httpBase = "http://" + ip;
        }
    }
    return httpBase;
}

bool MainWindow::shouldUseLocalPtz(const QString &httpBase) const
{
    QUrl url(httpBase);
    if (!url.isValid() || url.host().isEmpty()) {
        return false;
    }
    QHostAddress addr(url.host());
    if (addr.isNull()) {
        return url.host().compare("localhost", Qt::CaseInsensitive) == 0;
    }
    quint32 ip = addr.toIPv4Address();
    return (ip >= 0x0A000000u && ip <= 0x0AFFFFFFu) ||
           (ip >= 0xAC100000u && ip <= 0xAC1FFFFFu) ||
           (ip >= 0xC0A80000u && ip <= 0xC0A8FFFFu) ||
           (ip >= 0x7F000000u && ip <= 0x7FFFFFFFu);
}

QUrl MainWindow::buildPtzUrl(const QString &httpBase, const QString &direction) const
{
    QUrl base(httpBase);
    if (base.scheme().isEmpty()) {
        base = QUrl("http://" + httpBase);
    }
    base.setPath("/xsw/api/ptz/control");

    QMap<QString, QString> params;
    params["channelId"] = "1";
    QString secret = qEnvironmentVariable("SMART_HOME_CAMERA_SECRET");
    if (secret.isEmpty()) {
        secret = "CHANGE_ME_CAMERA_SECRET";
    }
    params["secret"] = secret;
    params["speed"] = "69";
    params["t"] = QString::number(QDateTime::currentSecsSinceEpoch());
    params["value"] = direction;

    QStringList rawParts;
    for (auto it = params.constBegin(); it != params.constEnd(); ++it) {
        rawParts << it.key() + "=" + it.value();
    }
    QByteArray md5 = QCryptographicHash::hash(rawParts.join("&").toUtf8(), QCryptographicHash::Md5).toHex();

    params.remove("secret");
    params["token"] = QString::fromLatin1(md5);

    QUrlQuery query;
    for (auto it = params.constBegin(); it != params.constEnd(); ++it) {
        query.addQueryItem(it.key(), it.value());
    }
    base.setQuery(query);
    return base;
}

void MainWindow::playSelectedCamera()
{
    QString url = selectedCameraField(6);
    if (url.isEmpty()) {
        url = selectedCameraField(7);
    }
    if (url.isEmpty()) {
        QMessageBox::information(this, "提示", "请选择有播放地址的摄像头。");
        return;
    }
    streamEdit_->setText(url);
    player_->setMedia(QUrl(url));
    player_->play();
    appendConsole("播放实时流: " + url);
}

void MainWindow::openExternalPlayer()
{
    QString url = streamEdit_->text().trimmed();
    if (url.isEmpty()) {
        url = selectedCameraField(6);
    }
    if (url.isEmpty()) {
        return;
    }
    if (!QProcess::startDetached("ffplay", {"-fflags", "nobuffer", "-rtsp_transport", "tcp", url})) {
        QDesktopServices::openUrl(QUrl(url));
    }
}

void MainWindow::sendPtz()
{
    QPushButton *button = qobject_cast<QPushButton *>(sender());
    QString direction = button ? button->property("direction").toString() : "s";
    QString cameraId = selectedCameraField(0);
    if (cameraId.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择摄像头。");
        return;
    }
    QString httpBase = selectedCameraHttpBase();
    if (shouldUseLocalPtz(httpBase)) {
        QUrl url = buildPtzUrl(httpBase, direction);
        sendPtzViaCamera(url.toString(QUrl::FullyEncoded), direction);
        return;
    }

    QMap<QString, QString> fields;
    fields["camera_id"] = cameraId;
    fields["channel_id"] = "1";
    fields["speed"] = "69";
    fields["direction"] = direction;
    sendPtzViaServer(fields, direction);
}

void MainWindow::sendPtzViaCamera(const QString &urlText, const QString &direction)
{
    setPtzBusy(true);
    appendConsole(QString("PTZ local request direction=%1").arg(direction));

    QNetworkReply *reply = http_->get(QNetworkRequest(QUrl(urlText)));
    QTimer *timer = new QTimer(reply);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, reply, [reply]() {
        if (reply->isRunning()) {
            reply->abort();
        }
    });
    timer->start(2500);

    connect(reply, &QNetworkReply::finished, this, [this, reply, direction]() {
        QString message;
        if (reply->error() == QNetworkReply::NoError) {
            message = QString("PTZ local ok direction=%1 http=%2 body=%3")
                          .arg(direction)
                          .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt())
                          .arg(QString::fromUtf8(reply->readAll()).left(160));
        } else {
            message = QString("PTZ local failed direction=%1 error=%2")
                          .arg(direction, reply->errorString());
        }
        appendConsole(message);
        reply->deleteLater();
        setPtzBusy(false);
    });
}

void MainWindow::sendPtzViaServer(const QMap<QString, QString> &fields, const QString &direction)
{
    setPtzBusy(true);
    appendConsole(QString("PTZ server request direction=%1").arg(direction));

    const QString host = api_->host();
    const quint16 port = api_->port();
    const QString token = token_;
    QtConcurrent::run([this, host, port, token, fields, direction]() {
        QMap<QString, QString> requestFields = fields;
        requestFields["token"] = token;

        ApiClient client;
        client.setServer(host, port);
        Packet packet;
        QString error;
        bool success = client.request(MSG_PTZ_CONTROL_REQ, requestFields, packet, error, 3000);
        QMap<QString, QString> resp = success ? decodeFields(packet.value) : QMap<QString, QString>();
        QString message = success
            ? QString("%1 code=%2 message=%3").arg(messageName(packet.type), resp.value("code"), resp.value("message"))
            : QString("PTZ server failed direction=%1 error=%2").arg(direction, error);
        QMetaObject::invokeMethod(this, [this, message]() {
            appendConsole(message);
            setPtzBusy(false);
        }, Qt::QueuedConnection);
    });
}

void MainWindow::setPtzBusy(bool busy)
{
    pendingPtz_ += busy ? 1 : -1;
    if (pendingPtz_ < 0) {
        pendingPtz_ = 0;
    }
    bool enabled = pendingPtz_ == 0;
    for (QPushButton *button : ptzButtons_) {
        if (button) {
            button->setEnabled(enabled);
        }
    }
}

void MainWindow::startRecord()
{
    QString cameraId = selectedCameraField(0);
    if (cameraId.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择摄像头。");
        return;
    }
    bool accepted = false;
    int seconds = QInputDialog::getInt(this, "录像时长", "秒数", 30, 5, 3600, 5, &accepted);
    if (!accepted) {
        return;
    }
    QMap<QString, QString> fields;
    fields["camera_id"] = cameraId;
    fields["channel"] = "0";
    fields["seconds"] = QString::number(seconds);
    Packet packet = call(MSG_RECORD_START_REQ, fields);
    QMap<QString, QString> resp = decodeFields(packet.value);
    if (resp.value("code") == "0") {
        refreshRecords();
    }
}

void MainWindow::stopRecord()
{
    QString cameraId = selectedCameraField(0);
    if (cameraId.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择摄像头。");
        return;
    }
    call(MSG_RECORD_STOP_REQ, {{"camera_id", cameraId}});
}

void MainWindow::refreshRecords()
{
    QMap<QString, QString> fields;
    if (!selectedCameraField(0).isEmpty()) {
        fields["camera_id"] = selectedCameraField(0);
    }
    Packet packet = call(MSG_RECORD_LIST_REQ, fields);
    QMap<QString, QString> resp = decodeFields(packet.value);
    QStringList lines = resp.value("data").split('\n', Qt::SkipEmptyParts);
    recordTable_->setRowCount(lines.size());
    for (int r = 0; r < lines.size(); ++r) {
        QStringList cols = lines[r].split('|');
        for (int c = 0; c < recordTable_->columnCount(); ++c) {
            recordTable_->setItem(r, c, new QTableWidgetItem(c < cols.size() ? cols[c] : ""));
        }
    }
}

void MainWindow::playSelectedRecord()
{
    int row = recordTable_->currentRow();
    if (row < 0 || !recordTable_->item(row, 8)) {
        return;
    }
    QString url = recordTable_->item(row, 8)->text();
    if (url.isEmpty() || url.startsWith("/")) {
        QMessageBox::information(this, "录像路径", "录像文件在服务器本地: " + url);
        return;
    }
    streamEdit_->setText(url);
    player_->setMedia(QUrl(url));
    player_->play();
}

void MainWindow::refreshKitchen()
{
    Packet packet = call(MSG_KITCHEN_STATUS_REQ, {});
    QMap<QString, QString> resp = decodeFields(packet.value);
    QStringList lines = resp.value("data").split('\n', Qt::SkipEmptyParts);
    kitchenTable_->setRowCount(lines.size());
    for (int r = 0; r < lines.size(); ++r) {
        QStringList cols = lines[r].split('|');
        for (int c = 0; c < kitchenTable_->columnCount(); ++c) {
            kitchenTable_->setItem(r, c, new QTableWidgetItem(c < cols.size() ? cols[c] : ""));
        }
    }
}

void MainWindow::submitKitchenDemo()
{
    QMap<QString, QString> fields;
    fields["device_id"] = "kitchen-001";
    fields["device_name"] = "厨房环境传感器";
    fields["temperature"] = QString::number(24 + (QDateTime::currentSecsSinceEpoch() % 8));
    fields["humidity"] = "48";
    fields["smoke"] = "0.02";
    fields["gas"] = "0.01";
    fields["flame"] = "0";
    fields["water_level"] = "72.5";
    fields["status"] = "normal";
    call(MSG_KITCHEN_REPORT_REQ, fields);
    refreshKitchen();
}

void MainWindow::refreshLogs()
{
    Packet packet = call(MSG_LOG_QUERY_REQ, {{"limit", "100"}});
    QMap<QString, QString> resp = decodeFields(packet.value);
    QStringList lines = resp.value("data").split('\n', Qt::SkipEmptyParts);
    logTable_->setRowCount(lines.size());
    for (int r = 0; r < lines.size(); ++r) {
        QStringList cols = lines[r].split('|');
        for (int c = 0; c < logTable_->columnCount(); ++c) {
            logTable_->setItem(r, c, new QTableWidgetItem(c < cols.size() ? cols[c] : ""));
        }
    }
}

void MainWindow::appendConsole(const QString &text)
{
    if (console_) {
        console_->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss ") + text);
    }
}
