#ifndef LOADINGDIALOG_H
#define LOADINGDIALOG_H

#include <QDialog>
#include <QString>

class QTimer;

class LoadingDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoadingDialog(const QString &nickname, QWidget *parent = nullptr);
    ~LoadingDialog() override;

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void advanceFrame();
    void finishLoading();

private:
    QString m_nickname;
    QTimer *m_frameTimer;
    QTimer *m_finishTimer;
    int m_angle;
};

#endif // LOADINGDIALOG_H
