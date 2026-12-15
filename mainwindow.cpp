#include "mainwindow.h"
#include "digitaltimerwidget.h"
#include "ui_mainwindow.h"

#include <QPainter>
#include <QMessageBox>
#include <QPixmap>

namespace {

QPixmap createAvatarPixmap(int avatarId, int size)
{
    static const QColor BACK_COLORS[] = {
        QColor(217, 164, 65),
        QColor(91, 141, 239),
        QColor(80, 173, 117),
        QColor(204, 95, 95),
        QColor(151, 115, 207),
        QColor(67, 170, 173),
        QColor(229, 126, 74),
        QColor(189, 199, 84),
        QColor(219, 121, 175),
        QColor(96, 123, 139),
        QColor(236, 196, 77),
        QColor(115, 179, 211)
    };
    static const QColor FACE_COLORS[] = {
        QColor(255, 232, 190),
        QColor(246, 210, 166),
        QColor(230, 185, 142),
        QColor(255, 220, 175)
    };
    static const int COLOR_COUNT = sizeof(BACK_COLORS) / sizeof(BACK_COLORS[0]);
    static const int FACE_COUNT = sizeof(FACE_COLORS) / sizeof(FACE_COLORS[0]);

    int id = avatarId;
    if (id < 0) {
        id = 0;
    }

    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(BACK_COLORS[id % COLOR_COUNT]);
    painter.setPen(QPen(QColor(246, 237, 219), 2));
    painter.drawRoundedRect(1, 1, size - 2, size - 2, 8, 8);

    int faceSize = size - 18;
    QRect faceRect((size - faceSize) / 2, 10, faceSize, faceSize);
    painter.setBrush(FACE_COLORS[id % FACE_COUNT]);
    painter.setPen(QPen(QColor(80, 48, 32), 2));
    painter.drawEllipse(faceRect);

    painter.setBrush(QColor(45, 35, 30));
    painter.setPen(Qt::NoPen);
    int eyeY = faceRect.top() + faceRect.height() / 3;
    painter.drawEllipse(QPoint(faceRect.left() + faceRect.width() / 3, eyeY), 3, 4);
    painter.drawEllipse(QPoint(faceRect.right() - faceRect.width() / 3, eyeY), 3, 4);

    painter.setPen(QPen(QColor(130, 68, 52), 2, Qt::SolidLine, Qt::RoundCap));
    int mouthOffset = id % 3;
    if (mouthOffset == 0) {
        painter.drawArc(QRect(faceRect.left() + 13, faceRect.top() + 20, faceRect.width() - 26, 14), 200 * 16, 140 * 16);
    } else if (mouthOffset == 1) {
        painter.drawLine(faceRect.left() + 15, faceRect.bottom() - 12, faceRect.right() - 15, faceRect.bottom() - 12);
    } else {
        painter.drawArc(QRect(faceRect.left() + 13, faceRect.top() + 26, faceRect.width() - 26, 14), 20 * 16, 140 * 16);
    }

    painter.setBrush(QColor(62, 43, 35));
    painter.setPen(Qt::NoPen);
    if ((id % 2) == 0) {
        painter.drawPie(QRect(faceRect.left() + 1, faceRect.top() - 5, faceRect.width() - 2, 20), 0, 180 * 16);
    } else {
        painter.drawRoundedRect(faceRect.left() + 5, faceRect.top() - 2, faceRect.width() - 10, 12, 4, 4);
    }

    return pixmap;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(new Ui::MainWindow)
    , m_currentDifficulty(BoardWidget::Easy)
    , m_avatarId(0)
{
    m_ui->setupUi(this);
    setupConnections();
}

MainWindow::~MainWindow()
{
    delete m_ui;
}

void MainWindow::setPlayerName(const QString &playerName)
{
    setPlayerProfile(playerName, m_avatarId);
}

void MainWindow::setPlayerProfile(const QString &playerName, int avatarId)
{
    QString name = playerName.trimmed();
    if (name.isEmpty()) {
        return;
    }

    m_avatarId = avatarId;
    setWindowTitle(QStringLiteral("中国象棋 - %1").arg(name));
    m_ui->modeSubtitleLabel->setText(QStringLiteral("请选择对战模式"));
    m_ui->gamePlayerNameLabel->setText(name);
    m_ui->avatarLabel->setPixmap(createAvatarPixmap(m_avatarId, 52));
}

void MainWindow::setupConnections()
{
    connect(m_ui->aiButton, &QPushButton::clicked, this, &MainWindow::showDifficultyPage);
    connect(m_ui->matchButton, &QPushButton::clicked, this, &MainWindow::showMatchNotice);
    connect(m_ui->entertainmentButton, &QPushButton::clicked, this, &MainWindow::showEntertainmentPage);
    connect(m_ui->laiziModeButton, &QPushButton::clicked, this, &MainWindow::showLaiziNotice);
    connect(m_ui->skillModeButton, &QPushButton::clicked, this, &MainWindow::showSkillNotice);
    connect(m_ui->entertainmentBackButton, &QPushButton::clicked, this, &MainWindow::backToModePage);
    connect(m_ui->easyButton, &QPushButton::clicked, this, &MainWindow::startEasyGame);
    connect(m_ui->mediumButton, &QPushButton::clicked, this, &MainWindow::startMediumGame);
    connect(m_ui->masterButton, &QPushButton::clicked, this, &MainWindow::startMasterGame);
    connect(m_ui->difficultyBackButton, &QPushButton::clicked, this, &MainWindow::backToModePage);
    connect(m_ui->restartButton, &QPushButton::clicked, this, &MainWindow::restartGame);
    connect(m_ui->pauseButton, &QPushButton::clicked, this, &MainWindow::togglePauseGame);
    connect(m_ui->gameBackButton, &QPushButton::clicked, this, &MainWindow::backToModePage);
    connect(m_ui->boardWidget, &BoardWidget::statusChanged, this, &MainWindow::updateStatus);
    connect(m_ui->boardWidget, &BoardWidget::timerChanged, this, &MainWindow::updateTimer);
    connect(m_ui->boardWidget, &BoardWidget::gameFinished, this, &MainWindow::showGameResult);
}

void MainWindow::showDifficultyPage()
{
    m_ui->m_pages->setCurrentIndex(1);
}

void MainWindow::showMatchNotice()
{
    QMessageBox::information(this,
                             QStringLiteral("匹配对战"),
                             QStringLiteral("匹配对战功能暂未实现，当前版本请先体验人机象棋。"));
}

void MainWindow::showEntertainmentPage()
{
    m_ui->m_pages->setCurrentIndex(3);
}

void MainWindow::showLaiziNotice()
{
    QMessageBox::information(this,
                             QStringLiteral("癞子模式"),
                             QStringLiteral("癞子模式功能暂未实现，后续可接入新的玩法。"));
}

void MainWindow::showSkillNotice()
{
    QMessageBox::information(this,
                             QStringLiteral("技能模式"),
                             QStringLiteral("技能模式功能暂未实现，后续可接入新的玩法。"));
}

void MainWindow::startEasyGame()
{
    startGame(BoardWidget::Easy);
}

void MainWindow::startMediumGame()
{
    startGame(BoardWidget::Medium);
}

void MainWindow::startMasterGame()
{
    startGame(BoardWidget::Master);
}

void MainWindow::backToModePage()
{
    m_ui->m_pages->setCurrentIndex(0);
}

void MainWindow::restartGame()
{
    startGame(m_currentDifficulty);
}

void MainWindow::togglePauseGame()
{
    bool pause = !m_ui->boardWidget->isPaused();
    m_ui->boardWidget->setPaused(pause);
    m_ui->pauseButton->setText(pause ? QStringLiteral("继续游戏") : QStringLiteral("暂停游戏"));
}

void MainWindow::updateStatus(const QString &status)
{
    m_ui->statusLabel->setText(status);
}

void MainWindow::updateTimer(const QString &timerText)
{
    m_ui->timerWidget->setTimerText(timerText);
}

void MainWindow::showGameResult(const QString &result)
{
    QMessageBox::information(this, QStringLiteral("本局结束"), result);
}

void MainWindow::startGame(BoardWidget::Difficulty difficulty)
{
    m_currentDifficulty = difficulty;
    m_ui->gameTitleLabel->setText(QStringLiteral("人机象棋"));
    m_ui->difficultyInfoLabel->setText(QStringLiteral("难度：%1").arg(difficultyName(difficulty)));
    m_ui->timerWidget->setSeconds(10);
    m_ui->pauseButton->setText(QStringLiteral("暂停游戏"));
    m_ui->m_pages->setCurrentIndex(2);
    m_ui->boardWidget->startGame(difficulty);
}

QString MainWindow::difficultyName(BoardWidget::Difficulty difficulty) const
{
    if (difficulty == BoardWidget::Easy) {
        return QStringLiteral("简单");
    }

    if (difficulty == BoardWidget::Medium) {
        return QStringLiteral("中等");
    }

    return QStringLiteral("大师");
}
