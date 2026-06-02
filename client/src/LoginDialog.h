#ifndef LOGIN_DIALOG_H
#define LOGIN_DIALOG_H

#include "ApiClient.h"

#include <QDialog>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(ApiClient *api, QWidget *parent = nullptr);

    QString token() const { return token_; }
    QString username() const { return username_; }

private slots:
    void login();
    void registerUser();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void submit(quint32 type);
    void checkUsernameExists();
    void setUsernameHint(const QString &text, bool error);
    QString normalizedHost(quint16 *port) const;

    ApiClient *api_;
    QLineEdit *serverEdit_;
    QLineEdit *portEdit_;
    QLineEdit *usernameEdit_;
    QLineEdit *passwordEdit_;
    QLabel *usernameHint_;
    QString lastCheckedUsername_;
    QString token_;
    QString username_;
};

#endif
