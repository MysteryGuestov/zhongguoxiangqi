#include "logindialog.h"
#include "loadingdialog.h"
#include "mainwindow.h"

#include <QApplication>
#include <QDialog>
#include <QString>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QString playerName = LoginDialog::savedNickname();
    int avatarId = LoginDialog::savedAvatarId();
    if (!playerName.isEmpty()) {
        if (avatarId < 0) {
            avatarId = 0;
        }
        LoadingDialog loadingDialog(playerName);
        loadingDialog.exec();
    } else {
        LoginDialog loginDialog;
        if (loginDialog.exec() != QDialog::Accepted) {
            return 0;
        }

        playerName = loginDialog.nickname();
        avatarId = loginDialog.avatarId();
    }

    MainWindow window;
    window.setPlayerProfile(playerName, avatarId);
    window.show();

    return app.exec();
}
