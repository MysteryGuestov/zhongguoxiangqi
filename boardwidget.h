#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QPoint>
#include <QString>
#include <QVector>
#include <QWidget>

class QTimer;

class BoardWidget : public QWidget
{
    Q_OBJECT

public:
    enum Difficulty {
        Easy = 0,
        Medium,
        Master
    };

    explicit BoardWidget(QWidget *parent = nullptr);

    void startGame(Difficulty difficulty);
    Difficulty difficulty() const;
    void setPaused(bool paused);
    bool isPaused() const;

signals:
    void statusChanged(const QString &status);
    void timerChanged(const QString &timerText);
    void gameFinished(const QString &result);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void clearFloatingMessage();

private:
    struct ChessMove {
        int fromRow;
        int fromCol;
        int toRow;
        int toCol;
    };

    enum Piece {
        Empty = 0,
        RedGeneral,
        RedAdvisor,
        RedElephant,
        RedHorse,
        RedChariot,
        RedCannon,
        RedSoldier,
        BlackGeneral,
        BlackAdvisor,
        BlackElephant,
        BlackHorse,
        BlackChariot,
        BlackCannon,
        BlackSoldier
    };

    static const int BOARD_ROWS = 10;
    static const int BOARD_COLS = 9;

    void resetBoard();
    void setupInitialPieces();
    void drawBoard(QPainter &painter, const QRect &area, int step) const;
    void drawPieces(QPainter &painter, const QRect &area, int step) const;
    void drawPiece(QPainter &painter, const QPoint &center, int piece, int radius) const;
    void drawFloatingMessage(QPainter &painter) const;
    void showFloatingMessage(const QString &message);
    void startHumanTurnTimer(bool resetSeconds);
    void stopHumanTurnTimer();
    void onHumanTimerTick();
    void makeComputerMove();
    void makeRandomHumanMove();
    bool chooseComputerMove(ChessMove *outMove) const;
    int evaluateComputerMove(const ChessMove &move) const;
    int pieceValue(int piece) const;
    void movePiece(int fromRow, int fromCol, int toRow, int toCol);
    void switchTurn();
    bool isInside(int row, int col) const;
    bool isRedPiece(int piece) const;
    bool isBlackPiece(int piece) const;
    bool isCurrentSidePiece(int piece) const;
    bool isOpponentPiece(int piece) const;
    bool isLegalMove(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isBasicLegalMove(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isLegalGeneralMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const;
    bool isLegalAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const;
    bool isLegalElephantMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const;
    bool isLegalHorseMove(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isLegalChariotMove(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isLegalCannonMove(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isLegalSoldierMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const;
    bool isInPalace(int row, int col, int piece) const;
    bool isRiverCrossed(int row, int piece) const;
    bool wouldLeaveOwnGeneralInCheck(int fromRow, int fromCol, int toRow, int toCol) const;
    bool isSideInCheck(bool redSide) const;
    bool isSquareAttackedBy(int row, int col, bool redSide) const;
    bool findGeneral(bool redSide, int *outRow, int *outCol) const;
    bool areGeneralsFacing() const;
    bool hasAnyLegalMove(bool redSide) const;
    int countPiecesBetween(int fromRow, int fromCol, int toRow, int toCol) const;
    QString pieceText(int piece) const;
    QPoint cellFromPosition(const QPoint &position) const;
    QRect boardRect() const;

    QVector<QVector<int> > m_board;
    QTimer *m_computerTimer;
    QTimer *m_humanTimer;
    QTimer *m_messageTimer;
    Difficulty m_difficulty;
    bool m_gameOver;
    bool m_humanTurn;
    bool m_paused;
    int m_remainingSeconds;
    int m_selectedRow;
    int m_selectedCol;
    int m_lastRow;
    int m_lastCol;
    QString m_floatingMessage;
};

#endif // BOARDWIDGET_H
