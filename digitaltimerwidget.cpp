#include "digitaltimerwidget.h"

#include <QFont>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

DigitalTimerWidget::DigitalTimerWidget(QWidget *parent)
    : QWidget(parent)
    , m_displayLabel(new QLabel(QStringLiteral("00:10"), this))
{
    setObjectName(QStringLiteral("DigitalTimerWidget"));
    setMinimumSize(142, 44);
    setMaximumSize(150, 48);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    QFont font(QStringLiteral("Consolas"));
    font.setPointSize(21);
    font.setBold(true);
    font.setStyleHint(QFont::Monospace);

    m_displayLabel->setObjectName(QStringLiteral("DigitalTimerDisplay"));
    m_displayLabel->setAlignment(Qt::AlignCenter);
    m_displayLabel->setFont(font);
    m_displayLabel->setMinimumSize(134, 36);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 3, 4, 3);
    layout->addWidget(m_displayLabel);

    setStyleSheet(QStringLiteral(
        "DigitalTimerWidget {"
        "  background: #000000;"
        "  border: 1px solid #222222;"
        "  border-radius: 6px;"
        "}"
        "QLabel#DigitalTimerDisplay {"
        "  background: #000000;"
        "  color: #ff1f1f;"
        "  letter-spacing: 2px;"
        "}"));
}

QSize DigitalTimerWidget::sizeHint() const
{
    return QSize(146, 46);
}

void DigitalTimerWidget::setTimerText(const QString &timerText)
{
    int seconds = firstNumberInText(timerText);
    if (seconds >= 0) {
        setSeconds(seconds);
        return;
    }

    setSeconds(0);
}

void DigitalTimerWidget::setSeconds(int seconds)
{
    if (seconds < 0) {
        seconds = 0;
    }

    m_displayLabel->setText(formatSeconds(seconds));
}

QString DigitalTimerWidget::formatSeconds(int seconds) const
{
    int minutes = seconds / 60;
    int restSeconds = seconds % 60;
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(restSeconds, 2, 10, QLatin1Char('0'));
}

int DigitalTimerWidget::firstNumberInText(const QString &text) const
{
    int value = 0;
    bool found = false;

    for (int i = 0; i < text.length(); ++i) {
        QChar ch = text.at(i);
        if (ch.isDigit()) {
            found = true;
            value = value * 10 + ch.digitValue();
            continue;
        }

        if (found) {
            return value;
        }
    }

    return found ? value : -1;
}
