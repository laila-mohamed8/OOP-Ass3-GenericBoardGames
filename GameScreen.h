#pragma once

#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include <QtWidgets>
#include <QtConcurrent>
#include <functional>

enum class Kind { Standard, Column, Slide, Pyramid, Word, Numerical, Memory, Sus, Misere };

template <typename T>
class GameScreen : public QWidget {
public:
    using BoardPtr = std::shared_ptr<bgf::Board<T>>;
    using Players = std::array<std::shared_ptr<bgf::Player<T>>, 2>;

    GameScreen(Kind kind, const QString& title, const QString& rulesText,
               BoardPtr board, Players players,
               std::function<void()> backToMenu, std::function<void()> restartGame)
        : m_kind(kind), m_title(title), m_rules(rulesText),
          m_board(board), m_players(players), m_engine(board, players)
    {
        auto* outer = new QVBoxLayout(this);
        outer->setContentsMargins(20, 20, 20, 20);
        outer->setSpacing(14);

        auto* hud = new QFrame;
        hud->setObjectName("card");
        auto* hudLayout = new QVBoxLayout(hud);
        hudLayout->setContentsMargins(16, 12, 16, 12);
        hudLayout->setSpacing(4);

        auto* topRow = new QHBoxLayout;
        auto* heading = new QLabel(title);
        heading->setObjectName("sectionTitle");
        m_moves = new QLabel("Moves: 0");
        m_moves->setStyleSheet("font-size: 13px; color: #b7aec9; font-weight: 600;");
        topRow->addWidget(heading);
        topRow->addStretch();
        topRow->addWidget(m_moves);

        m_status = new QLabel;
        m_status->setStyleSheet("font-size: 14px; font-weight: 600; color: #5eead4;");
        m_score = new QLabel;
        m_score->setStyleSheet("font-size: 13px; color: #ddd5ec;");
        m_score->hide();

        hudLayout->addLayout(topRow);
        hudLayout->addWidget(m_status);
        hudLayout->addWidget(m_score);
        outer->addWidget(hud);

        auto* boardCard = new QFrame;
        boardCard->setObjectName("card");
        auto* boardLayout = new QVBoxLayout(boardCard);
        boardLayout->setContentsMargins(16, 16, 16, 16);
        boardLayout->setAlignment(Qt::AlignCenter);

        auto* grid = new QGridLayout;
        grid->setSpacing(6);
        for (int r = 0; r < m_board->get_rows(); ++r) {
            for (int c = 0; c < m_board->get_columns(); ++c) {
                auto* button = new QPushButton;
                button->setObjectName("cell");
                button->setFixedSize(60, 60);
                button->setCursor(Qt::PointingHandCursor);
                grid->addWidget(button, r, c);
                connect(button, &QPushButton::clicked, this, [this, r, c] { onClick(r, c); });

                const T value = m_board->get_cell(r, c);
                const bool blocked = value == T('#') ||
                                     (kind == Kind::Pyramid && value == T(' '));
                if (blocked) button->hide();
                m_cells.push_back(button);
            }
        }
        boardLayout->addLayout(grid);
        outer->addWidget(boardCard, 1);

        auto* bottomBar = new QHBoxLayout;
        bottomBar->setSpacing(10);
        m_choice = new QComboBox;
        if (kind == Kind::Word)
            for (char ch = 'A'; ch <= 'Z'; ++ch) m_choice->addItem(QString(QChar::fromLatin1(ch)));
        m_choice->setVisible(kind == Kind::Word || kind == Kind::Numerical);
        bottomBar->addWidget(m_choice);

        auto* rulesBtn = new QPushButton("Rules");
        rulesBtn->setObjectName("secondaryBtn");
        rulesBtn->setCursor(Qt::PointingHandCursor);
        bottomBar->addWidget(rulesBtn);
        bottomBar->addStretch();

        auto* restart = new QPushButton("Restart Match");
        restart->setObjectName("primaryBtn");
        restart->setCursor(Qt::PointingHandCursor);
        bottomBar->addWidget(restart);

        auto* back = new QPushButton("Back to Menu");
        back->setObjectName("secondaryBtn");
        back->setCursor(Qt::PointingHandCursor);
        bottomBar->addWidget(back);
        outer->addLayout(bottomBar);

        connect(rulesBtn, &QPushButton::clicked, this, [this] {
            QMessageBox::information(this, m_title + " — Rules", m_rules);
        });
        connect(restart, &QPushButton::clicked, this, [restartGame] { restartGame(); });
        connect(back, &QPushButton::clicked, this, [backToMenu] { backToMenu(); });

        connect(&m_watcher, &QFutureWatcherBase::finished, this, [this] {
            const auto move = m_watcher.result();
            if (move) play(*move);
            else m_status->setText("The computer could not choose a move.");
        });

        refresh();
        nextTurn();
    }

private:
    int current() const { return &m_engine.get_current_player() == m_players[0].get() ? 0 : 1; }
    bool isOver() const { return !m_result.isEmpty(); }
    bool computersTurn() const { return m_players[current()]->get_type() != bgf::PlayerType::HUMAN; }
    QString name(int i) const { return QString::fromStdString(m_players[i]->get_name()); }

    static bool isBlank(T v) { return v == T(0) || v == T(' ') || v == T('.'); }

    static QString text(T v) {
        if (isBlank(v)) return "";
        if constexpr (std::is_same_v<T, int>) return QString::number(v);
        else return QString(QChar::fromLatin1(v));
    }

    static QString symbolColor(const QString& label) {
        if (label == "X" || label == "S") return "#5eead4";
        if (label == "O" || label == "U") return "#f6bd60";
        if (label == "?") return "#a89ec2";
        return "#f3effa";
    }

    void onClick(int r, int c) {
        if (isOver() || computersTurn()) return;
        T symbol = m_players[current()]->get_symbol();

        if (m_kind == Kind::Column) {
            auto* four = dynamic_cast<FourInARowBoard*>(m_board.get());
            if (four && four->get_lowest_row(c) == -1) {
                m_status->setText("That column is full.");
                return;
            }
            play(bgf::Move<T>(0, c, symbol));
            return;
        }
        if (m_kind == Kind::Slide) {
            if (m_board->get_cell(r, c) == symbol) {
                m_from = std::make_pair(r, c);
                refresh();
            } else if (m_from) {
                play(bgf::Move<T>(r, c, symbol, m_from->first, m_from->second));
            } else {
                m_status->setText("Click one of your own pieces first.");
            }
            return;
        }
        if (m_kind == Kind::Word) symbol = T(m_choice->currentText()[0].toLatin1());
        if (m_kind == Kind::Numerical) symbol = T(m_choice->currentText().toInt());
        play(bgf::Move<T>(r, c, symbol));
    }

    void play(const bgf::Move<T>& move) {
        const auto before = m_board->get_display_matrix();
        if (!m_engine.submit_move(move)) {
            m_status->setText("That move is not allowed. Try another.");
            return;
        }
        m_from.reset();

        const auto after = m_board->get_display_matrix();
        bool foundDiff = false;
        for (int r = 0; r < static_cast<int>(after.size()) && !foundDiff; ++r) {
            for (int c = 0; c < static_cast<int>(after[r].size()); ++c) {
                if (after[r][c] != before[r][c] && !isBlank(after[r][c])) {
                    m_lastMove = std::make_pair(r, c);
                    foundDiff = true;
                    break;
                }
            }
        }
        if (!foundDiff) {
            m_lastMove = std::make_pair(move.get_x(), move.get_y());
        }

        if (m_engine.get_status() != bgf::GameStatus::IN_PROGRESS)
            m_result = QString::fromStdString(m_engine.get_status_message());
        else if (m_kind == Kind::Misere && m_board->is_win(m_engine.get_current_player()))
            m_result = name(current()) + " wins!";

        refresh();
        nextTurn();
    }

    void nextTurn() {
        if (isOver() || !computersTurn()) return;
        QTimer::singleShot(350, this, [this] {
            auto player = m_players[current()];
            auto board = m_board;
            m_watcher.setFuture(QtConcurrent::run([player, board] { return player->choose_move(); }));
        });
    }

    void refresh() {
        const auto matrix = m_board->get_display_matrix();
        const int columns = m_board->get_columns();
        const T symbol = m_players[current()]->get_symbol();

        int nonEmptyCount = 0;
        for (int i = 0; i < static_cast<int>(m_cells.size()); ++i) {
            const int r = i / columns, c = i % columns;
            if (!isBlank(matrix[r][c])) ++nonEmptyCount;

            QString label = text(matrix[r][c]);
            if (m_kind == Kind::Memory && !isOver() && !label.isEmpty()) label = "?";
            m_cells[i]->setText(label);

            QString bg = "#14101c";
            QString border = "#382f4d";
            if (m_lastMove == std::make_optional(std::make_pair(r, c))) {
                bg = "#251c38";
                border = "#c084fc";
            }
            if (m_from == std::make_optional(std::make_pair(r, c))) {
                bg = "#4a3514";
                border = "#f6bd60";
            }
            m_cells[i]->setStyleSheet(QString(
                "background-color: %1; border: 2px solid %2; color: %3;")
                .arg(bg, border, symbolColor(label)));
        }
        m_moves->setText(QString("Moves: %1").arg(nonEmptyCount));

        if (m_from) {
            for (const auto& mv : m_board->get_valid_moves(symbol)) {
                if (mv.get_origin() == m_from) {
                    const int idx = mv.get_x() * columns + mv.get_y();
                    m_cells[idx]->setStyleSheet(
                        "background-color: #134e4a; border: 2px solid #5eead4; color: #f3effa;");
                }
            }
        }

        if (m_kind == Kind::Numerical) {
            m_choice->clear();
            for (int n = current() == 0 ? 1 : 2; n <= 9; n += 2) {
                bool used = false;
                for (const auto& row : matrix)
                    for (T v : row)
                        if (v == T(n)) used = true;
                if (!used) m_choice->addItem(QString::number(n));
            }
        }

        if (auto* sus = dynamic_cast<SUSBoard*>(m_board.get())) {
            m_score->show();
            m_score->setText(QString("%1: %2    •    %3: %4")
                .arg(name(0)).arg(sus->get_score_p1()).arg(name(1)).arg(sus->get_score_p2()));
        }

        QString mark = text(symbol);
        if (m_kind == Kind::Numerical) mark = current() == 0 ? "odd" : "even";
        if (m_kind == Kind::Word) mark = "any letter";
        m_status->setText(isOver()
            ? "Result: " + m_result
            : name(current()) + " (" + mark + ")" + (computersTurn() ? " is thinking..." : ", your turn"));
    }

    Kind m_kind;
    QString m_title;
    QString m_rules;
    BoardPtr m_board;
    Players m_players;
    bgf::GameEngine<T> m_engine;
    std::vector<QPushButton*> m_cells;
    QLabel* m_status = nullptr;
    QLabel* m_score = nullptr;
    QLabel* m_moves = nullptr;
    QComboBox* m_choice = nullptr;
    std::optional<std::pair<int, int>> m_from;
    std::optional<std::pair<int, int>> m_lastMove;
    QString m_result;
    QFutureWatcher<std::optional<bgf::Move<T>>> m_watcher;
};