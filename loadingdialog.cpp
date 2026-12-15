#include "loadingdialog.h"

#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QTimer>

LoadingDialog::LoadingDialog(const QString &nickname, QWidget *parent)
    : QDialog(parent)
    , m_nickname(nickname)
    , m_frameTimer(new QTimer(this))
    , m_finishTimer(new QTimer(this))
    , m_angle(0)
{
    setWindowTitle(QStringLiteral("自动登录"));
    setModal(true);
    setFixedSize(360, 210);
    setStyleSheet(QStringLiteral("QDialog { background: #17202a; color: #f7f1de; }"));

    m_finishTimer->setSingleShot(true);
    connect(m_frameTimer, &QTimer::timeout, this, &LoadingDialog::advanceFrame);
    connect(m_finishTimer, &QTimer::timeout, this, &LoadingDialog::finishLoading);

    m_frameTimer->start(40);
    m_finishTimer->start(1100);
}

LoadingDialog::~LoadingDialog()
{
}

void LoadingDialog::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(23, 32, 42));

    QPoint center(width() / 2, 70);
    QRect spinnerRect(center.x() - 24, center.y() - 24, 48, 48);

    painter.setPen(QPen(QColor(70, 84, 96), 6, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(spinnerRect, 0, 360 * 16);

    painter.setPen(QPen(QColor(217, 164, 65), 6, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(spinnerRect, m_angle * 16, 110 * 16);

    QFont titleFont = painter.font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(QColor(247, 241, 222));
    painter.drawText(QRect(20, 116, width() - 40, 30),
                     Qt::AlignCenter,
                     QStringLiteral("正在登录..."));

    QFont nameFont = painter.font();
    nameFont.setPointSize(11);
    nameFont.setBold(false);
    painter.setFont(nameFont);
    painter.setPen(QColor(240, 213, 138));
    painter.drawText(QRect(20, 148, width() - 40, 28),
                     Qt::AlignCenter,
                     m_nickname);
}

void LoadingDialog::advanceFrame()
{
    m_angle += 18;
    if (m_angle >= 360) {
        m_angle -= 360;
    }

    update();
}

void LoadingDialog::finishLoading()
{
    accept();
}
