#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "boardwidget.h"

#include <QMainWindow>
#include <QString>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void setPlayerName(const QString &playerName);
    void setPlayerProfile(const QString &playerName, int avatarId);

private slots:
    void showDifficultyPage();
    void showMatchNotice();
    void showEntertainmentPage();
    void showLaiziNotice();
    void showSkillNotice();
    void startEasyGame();
    void startMediumGame();
    void startMasterGame();
    void backToModePage();
    void restartGame();
    void togglePauseGame();
    void updateStatus(const QString &status);
    void updateTimer(const QString &timerText);
    void showGameResult(const QString &result);

private:
    void setupConnections();
    void startGame(BoardWidget::Difficulty difficulty);
    QString difficultyName(BoardWidget::Difficulty difficulty) const;

    Ui::MainWindow *m_ui;
    BoardWidget::Difficulty m_currentDifficulty;
    int m_avatarId;
};

#endif // MAINWINDOW_H
