#include "boardwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QRandomGenerator>
#include <QTimer>

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent)
    , m_board(BOARD_ROWS, QVector<int>(BOARD_COLS, Empty))
    , m_computerTimer(new QTimer(this))
    , m_humanTimer(new QTimer(this))
    , m_messageTimer(new QTimer(this))
    , m_difficulty(Easy)
    , m_gameOver(false)
    , m_humanTurn(true)
    , m_paused(false)
    , m_remainingSeconds(10)
    , m_selectedRow(-1)
    , m_selectedCol(-1)
    , m_lastRow(-1)
    , m_lastCol(-1)
    , m_floatingMessage(QString())
{
    setMinimumSize(720, 720);
    setMouseTracking(true);
    m_computerTimer->setSingleShot(true);
    m_humanTimer->setSingleShot(false);
    m_messageTimer->setSingleShot(true);
    connect(m_computerTimer, &QTimer::timeout, this, &BoardWidget::makeComputerMove);
    connect(m_humanTimer, &QTimer::timeout, this, &BoardWidget::onHumanTimerTick);
    connect(m_messageTimer, &QTimer::timeout, this, &BoardWidget::clearFloatingMessage);
}

void BoardWidget::startGame(Difficulty difficulty)
{
    m_difficulty = difficulty;
    resetBoard();
    startHumanTurnTimer(true);
    emit statusChanged(QStringLiteral("你执红先行，请选择棋子"));
    update();
}

BoardWidget::Difficulty BoardWidget::difficulty() const
{
    return m_difficulty;
}

void BoardWidget::setPaused(bool paused)
{
    if (m_gameOver || m_paused == paused) {
        return;
    }

    m_paused = paused;

    if (m_paused) {
        m_computerTimer->stop();
        stopHumanTurnTimer();
        emit timerChanged(QStringLiteral("计时暂停"));
        emit statusChanged(QStringLiteral("游戏已暂停"));
        return;
    }

    emit statusChanged(m_humanTurn ? QStringLiteral("轮到你走棋") : QStringLiteral("电脑思考中..."));
    if (m_humanTurn) {
        startHumanTurnTimer(false);
    } else {
        emit timerChanged(QStringLiteral("等待电脑"));
        m_computerTimer->start(1200);
    }
}

bool BoardWidget::isPaused() const
{
    return m_paused;
}

void BoardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(247, 231, 190));

    QRect area = boardRect();
    int step = area.width() / (BOARD_COLS - 1);
    drawBoard(painter, area, step);
    drawPieces(painter, area, step);
    drawFloatingMessage(painter);
}

void BoardWidget::mousePressEvent(QMouseEvent *event)
{
    if (m_gameOver || m_paused || !m_humanTurn || event->button() != Qt::LeftButton) {
        return;
    }

    QPoint cell = cellFromPosition(event->pos());
    int row = cell.y();
    int col = cell.x();

    if (!isInside(row, col)) {
        return;
    }

    int targetPiece = m_board[row][col];
    if (isCurrentSidePiece(targetPiece)) {
        m_selectedRow = row;
        m_selectedCol = col;
        emit statusChanged(QStringLiteral("已选择棋子：%1").arg(pieceText(m_board[row][col])));
        update();
        return;
    }

    if (m_selectedRow < 0 || m_selectedCol < 0) {
        emit statusChanged(m_humanTurn ? QStringLiteral("红方请选择棋子") : QStringLiteral("黑方请选择棋子"));
        return;
    }

    if (targetPiece != Empty && !isOpponentPiece(targetPiece)) {
        return;
    }

    if (!isLegalMove(m_selectedRow, m_selectedCol, row, col)) {
        QString message = QStringLiteral("该走法不符合象棋规则");
        emit statusChanged(message);
        showFloatingMessage(message);
        return;
    }

    movePiece(m_selectedRow, m_selectedCol, row, col);
    switchTurn();
    if (!m_gameOver && !m_humanTurn) {
        stopHumanTurnTimer();
        emit timerChanged(QStringLiteral("等待电脑"));
        emit statusChanged(QStringLiteral("电脑思考中..."));
        m_computerTimer->start(900);
    }
    update();
}

void BoardWidget::movePiece(int fromRow, int fromCol, int toRow, int toCol)
{
    int movingPiece = m_board[fromRow][fromCol];
    int capturedPiece = m_board[toRow][toCol];
    m_board[toRow][toCol] = movingPiece;
    m_board[fromRow][fromCol] = Empty;
    m_lastRow = toRow;
    m_lastCol = toCol;
    m_selectedRow = -1;
    m_selectedCol = -1;

    if (capturedPiece == RedGeneral || capturedPiece == BlackGeneral) {
        m_gameOver = true;
        stopHumanTurnTimer();
        emit timerChanged(QStringLiteral("本局结束"));
        if (capturedPiece == BlackGeneral) {
            emit statusChanged(QStringLiteral("红方获胜"));
            emit gameFinished(QStringLiteral("红方获胜！"));
        } else {
            emit statusChanged(QStringLiteral("黑方获胜"));
            emit gameFinished(QStringLiteral("黑方获胜！"));
        }
        return;
    }
}

void BoardWidget::switchTurn()
{
    if (m_gameOver) {
        return;
    }

    m_humanTurn = !m_humanTurn;
    bool currentRedSide = m_humanTurn;
    if (isSideInCheck(currentRedSide)) {
        if (!hasAnyLegalMove(currentRedSide)) {
            m_gameOver = true;
            stopHumanTurnTimer();
            emit timerChanged(QStringLiteral("本局结束"));
            if (currentRedSide) {
                emit statusChanged(QStringLiteral("黑方获胜"));
                emit gameFinished(QStringLiteral("黑方将死红方，黑方获胜！"));
            } else {
                emit statusChanged(QStringLiteral("红方获胜"));
                emit gameFinished(QStringLiteral("红方将死黑方，红方获胜！"));
            }
            return;
        }

        emit statusChanged(currentRedSide ? QStringLiteral("红方被将军，请应将") : QStringLiteral("黑方被将军，请应将"));
        return;
    }

    emit statusChanged(currentRedSide ? QStringLiteral("红方回合，请走棋") : QStringLiteral("黑方回合，请走棋"));
}

void BoardWidget::resetBoard()
{
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            m_board[row][col] = Empty;
        }
    }

    setupInitialPieces();
    m_gameOver = false;
    m_humanTurn = true;
    m_paused = false;
    m_selectedRow = -1;
    m_selectedCol = -1;
    m_lastRow = -1;
    m_lastCol = -1;
    m_computerTimer->stop();
    stopHumanTurnTimer();
}

void BoardWidget::setupInitialPieces()
{
    const int redBackRank[BOARD_COLS] = {
        RedChariot, RedHorse, RedElephant, RedAdvisor, RedGeneral,
        RedAdvisor, RedElephant, RedHorse, RedChariot
    };
    const int blackBackRank[BOARD_COLS] = {
        BlackChariot, BlackHorse, BlackElephant, BlackAdvisor, BlackGeneral,
        BlackAdvisor, BlackElephant, BlackHorse, BlackChariot
    };

    for (int col = 0; col < BOARD_COLS; ++col) {
        m_board[9][col] = redBackRank[col];
        m_board[0][col] = blackBackRank[col];
    }

    m_board[7][1] = RedCannon;
    m_board[7][7] = RedCannon;
    m_board[2][1] = BlackCannon;
    m_board[2][7] = BlackCannon;

    for (int col = 0; col < BOARD_COLS; col += 2) {
        m_board[6][col] = RedSoldier;
        m_board[3][col] = BlackSoldier;
    }
}

void BoardWidget::drawBoard(QPainter &painter, const QRect &area, int step) const
{
    QPen linePen(QColor(77, 48, 27), 2);
    painter.setPen(linePen);

    for (int row = 0; row < BOARD_ROWS; ++row) {
        int y = area.top() + row * step;
        painter.drawLine(area.left(), y, area.right(), y);
    }

    for (int col = 0; col < BOARD_COLS; ++col) {
        int x = area.left() + col * step;
        painter.drawLine(x, area.top(), x, area.top() + 4 * step);
        painter.drawLine(x, area.top() + 5 * step, x, area.bottom());
    }

    painter.drawLine(area.left() + 3 * step, area.top(), area.left() + 5 * step, area.top() + 2 * step);
    painter.drawLine(area.left() + 5 * step, area.top(), area.left() + 3 * step, area.top() + 2 * step);
    painter.drawLine(area.left() + 3 * step, area.bottom(), area.left() + 5 * step, area.bottom() - 2 * step);
    painter.drawLine(area.left() + 5 * step, area.bottom(), area.left() + 3 * step, area.bottom() - 2 * step);

    QFont riverFont = painter.font();
    riverFont.setPointSize(qMax(14, step / 3));
    riverFont.setBold(true);
    painter.setFont(riverFont);
    painter.setPen(QColor(92, 59, 34));

    QRect riverLeft(area.left(), area.top() + 4 * step, area.width() / 2, step);
    QRect riverRight(area.left() + area.width() / 2, area.top() + 4 * step, area.width() / 2, step);
    painter.drawText(riverLeft, Qt::AlignCenter, QStringLiteral("楚河"));
    painter.drawText(riverRight, Qt::AlignCenter, QStringLiteral("汉界"));
}

void BoardWidget::drawPieces(QPainter &painter, const QRect &area, int step) const
{
    int radius = qMax(18, step / 2 - 5);

    if (m_selectedRow >= 0 && m_selectedCol >= 0) {
        QPoint center(area.left() + m_selectedCol * step, area.top() + m_selectedRow * step);
        painter.setPen(QPen(QColor(208, 56, 42), 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, radius + 5, radius + 5);
    }

    if (m_lastRow >= 0 && m_lastCol >= 0) {
        QPoint center(area.left() + m_lastCol * step, area.top() + m_lastRow * step);
        painter.setPen(QPen(QColor(56, 120, 208), 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, radius + 2, radius + 2);
    }

    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            int piece = m_board[row][col];
            if (piece == Empty) {
                continue;
            }

            QPoint center(area.left() + col * step, area.top() + row * step);
            drawPiece(painter, center, piece, radius);
        }
    }
}

void BoardWidget::drawPiece(QPainter &painter, const QPoint &center, int piece, int radius) const
{
    QRadialGradient gradient(center - QPoint(radius / 3, radius / 3), radius * 2);
    gradient.setColorAt(0.0, QColor(255, 244, 214));
    gradient.setColorAt(1.0, QColor(210, 160, 92));

    painter.setBrush(gradient);
    painter.setPen(QPen(QColor(82, 48, 28), 2));
    painter.drawEllipse(center, radius, radius);

    QFont font = painter.font();
    font.setFamily(QStringLiteral("隶书"));
    font.setPointSize(qMax(14, radius - 7));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(isRedPiece(piece) ? QColor(188, 36, 32) : QColor(32, 32, 32));
    painter.drawText(QRect(center.x() - radius + 4, center.y() - radius + 4, radius * 2 - 8, radius * 2 - 8),
                     Qt::AlignCenter,
                     pieceText(piece));
}

void BoardWidget::drawFloatingMessage(QPainter &painter) const
{
    if (m_floatingMessage.isEmpty()) {
        return;
    }

    QFont font = painter.font();
    font.setPointSize(18);
    font.setBold(true);
    painter.setFont(font);

    QRect textRect = painter.fontMetrics().boundingRect(m_floatingMessage);
    int boxWidth = textRect.width() + 52;
    int boxHeight = 44;
    QRect box((width() - boxWidth) / 2, 28, boxWidth, boxHeight);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(16, 24, 32, 220));
    painter.drawRoundedRect(box, 8, 8);

    painter.setPen(QColor(240, 213, 138));
    painter.drawText(box, Qt::AlignCenter, m_floatingMessage);
}

void BoardWidget::showFloatingMessage(const QString &message)
{
    m_floatingMessage = message;
    m_messageTimer->start(700);
    update();
}

void BoardWidget::clearFloatingMessage()
{
    m_floatingMessage.clear();
    update();
}

void BoardWidget::startHumanTurnTimer(bool resetSeconds)
{
    if (!m_gameOver && !m_paused && m_humanTurn) {
        if (resetSeconds || m_remainingSeconds <= 0) {
            m_remainingSeconds = 10;
        }
        emit timerChanged(QStringLiteral("剩余 %1 秒").arg(m_remainingSeconds));
        m_humanTimer->start(1000);
    }
}

void BoardWidget::stopHumanTurnTimer()
{
    m_humanTimer->stop();
}

void BoardWidget::onHumanTimerTick()
{
    if (m_gameOver || m_paused || !m_humanTurn) {
        stopHumanTurnTimer();
        return;
    }

    --m_remainingSeconds;
    if (m_remainingSeconds > 0) {
        emit timerChanged(QStringLiteral("剩余 %1 秒").arg(m_remainingSeconds));
        return;
    }

    m_remainingSeconds = 10;
    emit timerChanged(QStringLiteral("剩余 %1 秒").arg(m_remainingSeconds));
    emit statusChanged(QStringLiteral("象棋规则改造中，请手动选择棋子"));
}

void BoardWidget::makeComputerMove()
{
    if (m_gameOver || m_paused || m_humanTurn) {
        return;
    }

    ChessMove move;
    if (!chooseComputerMove(&move)) {
        m_gameOver = true;
        emit timerChanged(QStringLiteral("本局结束"));
        emit statusChanged(QStringLiteral("红方获胜"));
        emit gameFinished(QStringLiteral("黑方无合法走法，红方获胜！"));
        return;
    }

    movePiece(move.fromRow, move.fromCol, move.toRow, move.toCol);
    switchTurn();
    if (!m_gameOver) {
        startHumanTurnTimer(true);
    }
    update();
}

void BoardWidget::makeRandomHumanMove()
{
    emit statusChanged(QStringLiteral("自动走棋逻辑将在后续步骤接入"));
}

bool BoardWidget::chooseComputerMove(ChessMove *outMove) const
{
    if (outMove == nullptr) {
        return false;
    }

    QVector<ChessMove> bestMoves;
    int bestScore = -1000000;

    for (int fromRow = 0; fromRow < BOARD_ROWS; ++fromRow) {
        for (int fromCol = 0; fromCol < BOARD_COLS; ++fromCol) {
            if (!isBlackPiece(m_board[fromRow][fromCol])) {
                continue;
            }

            for (int toRow = 0; toRow < BOARD_ROWS; ++toRow) {
                for (int toCol = 0; toCol < BOARD_COLS; ++toCol) {
                    if (!isLegalMove(fromRow, fromCol, toRow, toCol)) {
                        continue;
                    }

                    ChessMove move = {fromRow, fromCol, toRow, toCol};
                    int score = evaluateComputerMove(move);
                    if (m_difficulty == Easy) {
                        score = 0;
                    }

                    if (score > bestScore) {
                        bestMoves.clear();
                        bestScore = score;
                    }

                    if (score == bestScore) {
                        bestMoves.append(move);
                    }
                }
            }
        }
    }

    if (bestMoves.isEmpty()) {
        return false;
    }

    int index = QRandomGenerator::global()->bounded(bestMoves.size());
    *outMove = bestMoves[index];
    return true;
}

int BoardWidget::evaluateComputerMove(const ChessMove &move) const
{
    int capturedValue = pieceValue(m_board[move.toRow][move.toCol]);
    int movingValue = pieceValue(m_board[move.fromRow][move.fromCol]);
    int score = capturedValue * 10;

    if (m_difficulty == Medium || m_difficulty == Master) {
        int centerDistance = qAbs(move.toCol - 4) + qAbs(move.toRow - 4);
        score += qMax(0, 16 - centerDistance);
    }

    if (m_difficulty == Master) {
        BoardWidget *self = const_cast<BoardWidget *>(this);
        int movingPiece = self->m_board[move.fromRow][move.fromCol];
        int capturedPiece = self->m_board[move.toRow][move.toCol];
        self->m_board[move.toRow][move.toCol] = movingPiece;
        self->m_board[move.fromRow][move.fromCol] = Empty;
        if (self->isSideInCheck(true)) {
            score += 500;
        }
        if (self->isSquareAttackedBy(move.toRow, move.toCol, true)) {
            score -= movingValue * 6;
        }
        self->m_board[move.fromRow][move.fromCol] = movingPiece;
        self->m_board[move.toRow][move.toCol] = capturedPiece;
    }

    return score;
}

int BoardWidget::pieceValue(int piece) const
{
    switch (piece) {
    case RedGeneral:
    case BlackGeneral:
        return 10000;
    case RedChariot:
    case BlackChariot:
        return 900;
    case RedCannon:
    case BlackCannon:
        return 450;
    case RedHorse:
    case BlackHorse:
        return 400;
    case RedAdvisor:
    case BlackAdvisor:
    case RedElephant:
    case BlackElephant:
        return 200;
    case RedSoldier:
    case BlackSoldier:
        return 100;
    default:
        return 0;
    }
}

bool BoardWidget::isInside(int row, int col) const
{
    return row >= 0 && row < BOARD_ROWS && col >= 0 && col < BOARD_COLS;
}

bool BoardWidget::isRedPiece(int piece) const
{
    return piece >= RedGeneral && piece <= RedSoldier;
}

bool BoardWidget::isBlackPiece(int piece) const
{
    return piece >= BlackGeneral && piece <= BlackSoldier;
}

bool BoardWidget::isCurrentSidePiece(int piece) const
{
    return m_humanTurn ? isRedPiece(piece) : isBlackPiece(piece);
}

bool BoardWidget::isOpponentPiece(int piece) const
{
    if (piece == Empty) {
        return false;
    }

    return m_humanTurn ? isBlackPiece(piece) : isRedPiece(piece);
}

bool BoardWidget::isLegalMove(int fromRow, int fromCol, int toRow, int toCol) const
{
    return isBasicLegalMove(fromRow, fromCol, toRow, toCol)
        && !wouldLeaveOwnGeneralInCheck(fromRow, fromCol, toRow, toCol);
}

bool BoardWidget::isBasicLegalMove(int fromRow, int fromCol, int toRow, int toCol) const
{
    if (!isInside(fromRow, fromCol) || !isInside(toRow, toCol)) {
        return false;
    }

    if (fromRow == toRow && fromCol == toCol) {
        return false;
    }

    int piece = m_board[fromRow][fromCol];
    int targetPiece = m_board[toRow][toCol];
    if (piece == Empty) {
        return false;
    }

    if ((isRedPiece(piece) && isRedPiece(targetPiece)) || (isBlackPiece(piece) && isBlackPiece(targetPiece))) {
        return false;
    }

    switch (piece) {
    case RedGeneral:
    case BlackGeneral:
        return isLegalGeneralMove(fromRow, fromCol, toRow, toCol, piece);
    case RedAdvisor:
    case BlackAdvisor:
        return isLegalAdvisorMove(fromRow, fromCol, toRow, toCol, piece);
    case RedElephant:
    case BlackElephant:
        return isLegalElephantMove(fromRow, fromCol, toRow, toCol, piece);
    case RedHorse:
    case BlackHorse:
        return isLegalHorseMove(fromRow, fromCol, toRow, toCol);
    case RedChariot:
    case BlackChariot:
        return isLegalChariotMove(fromRow, fromCol, toRow, toCol);
    case RedCannon:
    case BlackCannon:
        return isLegalCannonMove(fromRow, fromCol, toRow, toCol);
    case RedSoldier:
    case BlackSoldier:
        return isLegalSoldierMove(fromRow, fromCol, toRow, toCol, piece);
    default:
        return false;
    }
}

bool BoardWidget::isLegalGeneralMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const
{
    int targetPiece = m_board[toRow][toCol];
    if ((piece == RedGeneral && targetPiece == BlackGeneral)
        || (piece == BlackGeneral && targetPiece == RedGeneral)) {
        return fromCol == toCol && countPiecesBetween(fromRow, fromCol, toRow, toCol) == 0;
    }

    int rowDistance = qAbs(toRow - fromRow);
    int colDistance = qAbs(toCol - fromCol);
    return isInPalace(toRow, toCol, piece) && rowDistance + colDistance == 1;
}

bool BoardWidget::isLegalAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const
{
    return isInPalace(toRow, toCol, piece)
        && qAbs(toRow - fromRow) == 1
        && qAbs(toCol - fromCol) == 1;
}

bool BoardWidget::isLegalElephantMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const
{
    if (qAbs(toRow - fromRow) != 2 || qAbs(toCol - fromCol) != 2) {
        return false;
    }

    if (isRedPiece(piece) && toRow < 5) {
        return false;
    }

    if (isBlackPiece(piece) && toRow > 4) {
        return false;
    }

    int eyeRow = (fromRow + toRow) / 2;
    int eyeCol = (fromCol + toCol) / 2;
    return m_board[eyeRow][eyeCol] == Empty;
}

bool BoardWidget::isLegalHorseMove(int fromRow, int fromCol, int toRow, int toCol) const
{
    int rowDistance = qAbs(toRow - fromRow);
    int colDistance = qAbs(toCol - fromCol);
    if (!((rowDistance == 2 && colDistance == 1) || (rowDistance == 1 && colDistance == 2))) {
        return false;
    }

    int legRow = fromRow;
    int legCol = fromCol;
    if (rowDistance == 2) {
        legRow = fromRow + ((toRow > fromRow) ? 1 : -1);
    } else {
        legCol = fromCol + ((toCol > fromCol) ? 1 : -1);
    }

    return m_board[legRow][legCol] == Empty;
}

bool BoardWidget::isLegalChariotMove(int fromRow, int fromCol, int toRow, int toCol) const
{
    if (fromRow != toRow && fromCol != toCol) {
        return false;
    }

    return countPiecesBetween(fromRow, fromCol, toRow, toCol) == 0;
}

bool BoardWidget::isLegalCannonMove(int fromRow, int fromCol, int toRow, int toCol) const
{
    if (fromRow != toRow && fromCol != toCol) {
        return false;
    }

    int targetPiece = m_board[toRow][toCol];
    int piecesBetween = countPiecesBetween(fromRow, fromCol, toRow, toCol);
    if (targetPiece == Empty) {
        return piecesBetween == 0;
    }

    return piecesBetween == 1;
}

bool BoardWidget::isLegalSoldierMove(int fromRow, int fromCol, int toRow, int toCol, int piece) const
{
    int rowDelta = toRow - fromRow;
    int colDelta = toCol - fromCol;

    if (isRedPiece(piece)) {
        if (rowDelta == -1 && colDelta == 0) {
            return true;
        }

        return isRiverCrossed(fromRow, piece) && rowDelta == 0 && qAbs(colDelta) == 1;
    }

    if (rowDelta == 1 && colDelta == 0) {
        return true;
    }

    return isRiverCrossed(fromRow, piece) && rowDelta == 0 && qAbs(colDelta) == 1;
}

bool BoardWidget::isInPalace(int row, int col, int piece) const
{
    if (col < 3 || col > 5) {
        return false;
    }

    if (isRedPiece(piece)) {
        return row >= 7 && row <= 9;
    }

    return row >= 0 && row <= 2;
}

bool BoardWidget::isRiverCrossed(int row, int piece) const
{
    if (isRedPiece(piece)) {
        return row <= 4;
    }

    return row >= 5;
}

bool BoardWidget::wouldLeaveOwnGeneralInCheck(int fromRow, int fromCol, int toRow, int toCol) const
{
    int movingPiece = m_board[fromRow][fromCol];
    bool redSide = isRedPiece(movingPiece);
    BoardWidget *self = const_cast<BoardWidget *>(this);
    int capturedPiece = self->m_board[toRow][toCol];

    self->m_board[toRow][toCol] = movingPiece;
    self->m_board[fromRow][fromCol] = Empty;
    bool inCheck = self->isSideInCheck(redSide);
    self->m_board[fromRow][fromCol] = movingPiece;
    self->m_board[toRow][toCol] = capturedPiece;

    return inCheck;
}

bool BoardWidget::isSideInCheck(bool redSide) const
{
    int generalRow = -1;
    int generalCol = -1;
    if (!findGeneral(redSide, &generalRow, &generalCol)) {
        return true;
    }

    if (areGeneralsFacing()) {
        return true;
    }

    return isSquareAttackedBy(generalRow, generalCol, !redSide);
}

bool BoardWidget::isSquareAttackedBy(int row, int col, bool redSide) const
{
    for (int fromRow = 0; fromRow < BOARD_ROWS; ++fromRow) {
        for (int fromCol = 0; fromCol < BOARD_COLS; ++fromCol) {
            int piece = m_board[fromRow][fromCol];
            if (piece == Empty) {
                continue;
            }

            if (redSide && !isRedPiece(piece)) {
                continue;
            }

            if (!redSide && !isBlackPiece(piece)) {
                continue;
            }

            if (isBasicLegalMove(fromRow, fromCol, row, col)) {
                return true;
            }
        }
    }

    return false;
}

bool BoardWidget::findGeneral(bool redSide, int *outRow, int *outCol) const
{
    int general = redSide ? RedGeneral : BlackGeneral;
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            if (m_board[row][col] == general) {
                if (outRow != nullptr) {
                    *outRow = row;
                }
                if (outCol != nullptr) {
                    *outCol = col;
                }
                return true;
            }
        }
    }

    return false;
}

bool BoardWidget::areGeneralsFacing() const
{
    int redRow = -1;
    int redCol = -1;
    int blackRow = -1;
    int blackCol = -1;
    if (!findGeneral(true, &redRow, &redCol) || !findGeneral(false, &blackRow, &blackCol)) {
        return false;
    }

    if (redCol != blackCol) {
        return false;
    }

    return countPiecesBetween(redRow, redCol, blackRow, blackCol) == 0;
}

bool BoardWidget::hasAnyLegalMove(bool redSide) const
{
    for (int fromRow = 0; fromRow < BOARD_ROWS; ++fromRow) {
        for (int fromCol = 0; fromCol < BOARD_COLS; ++fromCol) {
            int piece = m_board[fromRow][fromCol];
            if (piece == Empty) {
                continue;
            }

            if (redSide && !isRedPiece(piece)) {
                continue;
            }

            if (!redSide && !isBlackPiece(piece)) {
                continue;
            }

            for (int toRow = 0; toRow < BOARD_ROWS; ++toRow) {
                for (int toCol = 0; toCol < BOARD_COLS; ++toCol) {
                    if (isLegalMove(fromRow, fromCol, toRow, toCol)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

int BoardWidget::countPiecesBetween(int fromRow, int fromCol, int toRow, int toCol) const
{
    if (fromRow != toRow && fromCol != toCol) {
        return -1;
    }

    int rowStep = 0;
    int colStep = 0;
    if (toRow > fromRow) {
        rowStep = 1;
    } else if (toRow < fromRow) {
        rowStep = -1;
    }

    if (toCol > fromCol) {
        colStep = 1;
    } else if (toCol < fromCol) {
        colStep = -1;
    }

    int count = 0;
    int row = fromRow + rowStep;
    int col = fromCol + colStep;
    while (row != toRow || col != toCol) {
        if (m_board[row][col] != Empty) {
            ++count;
        }
        row += rowStep;
        col += colStep;
    }

    return count;
}

QString BoardWidget::pieceText(int piece) const
{
    switch (piece) {
    case RedGeneral:
        return QStringLiteral("帅");
    case RedAdvisor:
        return QStringLiteral("仕");
    case RedElephant:
        return QStringLiteral("相");
    case RedHorse:
    case BlackHorse:
        return QStringLiteral("马");
    case RedChariot:
    case BlackChariot:
        return QStringLiteral("车");
    case RedCannon:
    case BlackCannon:
        return QStringLiteral("炮");
    case RedSoldier:
        return QStringLiteral("兵");
    case BlackGeneral:
        return QStringLiteral("将");
    case BlackAdvisor:
        return QStringLiteral("士");
    case BlackElephant:
        return QStringLiteral("象");
    case BlackSoldier:
        return QStringLiteral("卒");
    default:
        return QString();
    }
}

QPoint BoardWidget::cellFromPosition(const QPoint &position) const
{
    QRect area = boardRect();
    int step = area.width() / (BOARD_COLS - 1);
    int col = qRound((position.x() - area.left()) / static_cast<double>(step));
    int row = qRound((position.y() - area.top()) / static_cast<double>(step));

    QPoint center(area.left() + col * step, area.top() + row * step);
    if ((center - position).manhattanLength() > step / 2) {
        return QPoint(-1, -1);
    }

    return QPoint(col, row);
}

QRect BoardWidget::boardRect() const
{
    int availableWidth = width() - 90;
    int availableHeight = height() - 90;
    int step = qMin(availableWidth / (BOARD_COLS - 1), availableHeight / (BOARD_ROWS - 1));
    step = qMax(step, 42);

    int boardWidth = step * (BOARD_COLS - 1);
    int boardHeight = step * (BOARD_ROWS - 1);
    int left = (width() - boardWidth) / 2;
    int top = (height() - boardHeight) / 2;
    return QRect(left, top, boardWidth, boardHeight);
}
