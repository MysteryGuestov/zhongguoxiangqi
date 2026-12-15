#ifndef DIGITALTIMERWIDGET_H
#define DIGITALTIMERWIDGET_H

#include <QString>
#include <QWidget>

class QLabel;

class DigitalTimerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DigitalTimerWidget(QWidget *parent = nullptr);

    QSize sizeHint() const override;

public slots:
    void setTimerText(const QString &timerText);
    void setSeconds(int seconds);

private:
    QString formatSeconds(int seconds) const;
    int firstNumberInText(const QString &text) const;

    QLabel *m_displayLabel;
};

#endif // DIGITALTIMERWIDGET_H
