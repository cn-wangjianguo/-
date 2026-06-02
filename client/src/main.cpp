#include "ApiClient.h"
#include "LoginDialog.h"
#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    ApiClient api;
    LoginDialog login(&api);
    if (login.exec() != QDialog::Accepted) {
        return 0;
    }

    MainWindow window(&api, login.token(), login.username());
    window.show();
    return app.exec();
}
