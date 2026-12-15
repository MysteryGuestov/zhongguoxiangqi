#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QString>

namespace Ui {
class LoginDialog;
}

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog() override;

    QString nickname() const;
    int avatarId() const;
    static QString savedNickname();
    static int savedAvatarId();
    static QString nicknameFilePath();

private:
    void setupUi();
    void setupConnections();
    void generateRandomNickname();
    void saveNickname();
    void acceptLogin();
    bool loadSavedNickname();
    QString createRandomNickname() const;
    int createRandomAvatarId() const;

    Ui::LoginDialog *m_ui;
    int m_avatarId;
};

#endif // LOGINDIALOG_H
