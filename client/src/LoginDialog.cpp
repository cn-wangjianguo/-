#include "LoginDialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrent>

LoginDialog::LoginDialog(ApiClient *api, QWidget *parent)
    : QDialog(parent), api_(api)
{
    setWindowTitle(QString::fromUtf8("智能家居监控系统 - 登录"));
    resize(420, 280);

    QLabel *title = new QLabel(QString::fromUtf8("智能家居监控系统"), this);
    QFont font = title->font();
    font.setPointSize(18);
    font.setBold(true);
    title->setFont(font);

    serverEdit_ = new QLineEdit("127.0.0.1", this);
    serverEdit_->setPlaceholderText(QString::fromUtf8("127.0.0.1 或 127.0.0.1:18000"));
    portEdit_ = new QLineEdit("18000", this);
    usernameEdit_ = new QLineEdit(this);
    usernameEdit_->installEventFilter(this);
    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setEchoMode(QLineEdit::Password);
    usernameHint_ = new QLabel(this);
    usernameHint_->setMinimumHeight(18);

    QFormLayout *form = new QFormLayout;
    form->addRow(QString::fromUtf8("服务器"), serverEdit_);
    form->addRow(QString::fromUtf8("端口"), portEdit_);
    form->addRow(QString::fromUtf8("用户名"), usernameEdit_);
    form->addRow(QString(), usernameHint_);
    form->addRow(QString::fromUtf8("密码"), passwordEdit_);

    QPushButton *loginButton = new QPushButton(QString::fromUtf8("登录"), this);
    QPushButton *registerButton = new QPushButton(QString::fromUtf8("注册"), this);
    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::login);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::registerUser);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(registerButton);
    buttons->addWidget(loginButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addLayout(form);
    layout->addLayout(buttons);
}

void LoginDialog::login()
{
    submit(MSG_LOGIN_REQ);
}

void LoginDialog::registerUser()
{
    submit(MSG_REGISTER_REQ);
}

bool LoginDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == usernameEdit_ && event->type() == QEvent::FocusOut) {
        checkUsernameExists();
    }
    return QDialog::eventFilter(watched, event);
}

QString LoginDialog::normalizedHost(quint16 *port) const
{
    QString host = serverEdit_->text().trimmed();
    quint16 parsed = static_cast<quint16>(portEdit_->text().toUShort());
    if (host.startsWith("http://")) {
        host.remove(0, 7);
    } else if (host.startsWith("https://")) {
        host.remove(0, 8);
    }
    int slash = host.indexOf('/');
    if (slash >= 0) {
        host = host.left(slash);
    }
    int colon = host.lastIndexOf(':');
    if (colon > 0) {
        bool ok = false;
        quint16 parsedPort = static_cast<quint16>(host.mid(colon + 1).toUShort(&ok));
        if (ok && parsedPort > 0) {
            parsed = parsedPort;
            host = host.left(colon);
        }
    }
    if (port) {
        *port = parsed;
    }
    return host;
}

void LoginDialog::checkUsernameExists()
{
    QString username = usernameEdit_->text().trimmed();
    if (username.isEmpty()) {
        setUsernameHint(QString(), false);
        lastCheckedUsername_.clear();
        return;
    }
    if (username == lastCheckedUsername_) {
        return;
    }
    lastCheckedUsername_ = username;

    quint16 port = 0;
    QString host = normalizedHost(&port);
    if (host.isEmpty() || port == 0) {
        setUsernameHint(QString::fromUtf8("请先填写服务器和端口"), true);
        return;
    }

    setUsernameHint(QString::fromUtf8("正在检查用户名..."), false);
    QPointer<LoginDialog> self(this);
    QtConcurrent::run([self, host, port, username]() {
        ApiClient client;
        client.setServer(host, port);
        QMap<QString, QString> fields;
        fields["username"] = username;
        Packet packet;
        QString error;
        bool ok = client.request(MSG_USER_EXISTS_REQ, fields, packet, error, 1500);
        QMap<QString, QString> resp = ok ? decodeFields(packet.value) : QMap<QString, QString>();
        if (!self) {
            return;
        }
        QMetaObject::invokeMethod(self, [self, username, ok, resp]() {
            if (!self || self->usernameEdit_->text().trimmed() != username) {
                return;
            }
            if (!ok) {
                self->lastCheckedUsername_.clear();
                self->setUsernameHint(QString::fromUtf8("暂时无法检查用户名"), true);
                return;
            }
            if (resp.value("exists") == "1") {
                self->setUsernameHint(QString::fromUtf8("用户名存在"), false);
            } else {
                self->setUsernameHint(QString::fromUtf8("用户名不存在"), true);
            }
        }, Qt::QueuedConnection);
    });
}

void LoginDialog::setUsernameHint(const QString &text, bool error)
{
    usernameHint_->setText(text);
    usernameHint_->setStyleSheet(error ? "color: #d93025;" : "color: #188038;");
}

void LoginDialog::submit(quint32 type)
{
    quint16 port = 0;
    QString host = normalizedHost(&port);
    portEdit_->setText(QString::number(port));

    QString username = usernameEdit_->text().trimmed();
    QString password = passwordEdit_->text();
    if (host.isEmpty() || port == 0 || username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("提示"),
                             QString::fromUtf8("请填写服务器、端口、用户名和密码。"));
        return;
    }

    api_->setServer(host, port);
    setWindowTitle(QString::fromUtf8("智能家居监控系统 - 登录 [%1:%2]").arg(host).arg(port));
    Packet packet;
    QString error;
    QMap<QString, QString> fields;
    fields["username"] = username;
    fields["password"] = password;
    if (!api_->request(type, fields, packet, error)) {
        QMessageBox::warning(this, QString::fromUtf8("网络错误"), error);
        return;
    }

    QMap<QString, QString> resp = decodeFields(packet.value);
    QString code = resp.value("code");
    QString message = resp.value("message");
    if (code == "0") {
        if (type == MSG_LOGIN_REQ) {
            token_ = resp.value("token");
            username_ = resp.value("username", username);
            accept();
        } else {
            lastCheckedUsername_.clear();
            setUsernameHint(QString::fromUtf8("用户名存在"), false);
            QMessageBox::information(this, QString::fromUtf8("注册成功"),
                                     QString::fromUtf8("注册成功，现在可以登录。"));
        }
    } else {
        QMessageBox::warning(this, messageName(packet.type),
                             message.isEmpty() ? QString::fromUtf8("操作失败") : message);
    }
}
