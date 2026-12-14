#include "GameScreen.h"
#include "InfinityXO_Game.h"
#include "XO5x5_Game.h"
#include "WordXO_Game.h"
#include "MemoryXO_Game.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"
#include "FourByFourBoard.H"
#include "PyramidBoard.H"
#include "NumericalBoard_update.h"

#include <array>

struct Setup {
    QString title;
    QString rules;
    int type[2];
    std::string name[2];
    std::function<void()> back;
    std::function<void()> restart;
};

struct GameInfo {
    QString name;
    QString tag;
    QString hint;
    QString rules;
};

template <typename AI, typename... Extra>
std::shared_ptr<bgf::Player<char>> makePlayer(int type, const std::string& name, char symbol, Extra... extra) {
    if (type == 1) return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == 2) return std::make_shared<AI>(name, symbol, extra...);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

template <typename BoardT, typename AI>
QWidget* build(Kind kind, const Setup& s, char first = 'X', char second = 'O') {
    return new GameScreen<char>(kind, s.title, s.rules, std::make_shared<BoardT>(),
        { makePlayer<AI>(s.type[0], s.name[0], first),
          makePlayer<AI>(s.type[1], s.name[1], second) }, s.back, s.restart);
}

QWidget* buildNumerical(const Setup& s) {
    GameScreen<int>::Players players;
    for (int i = 0; i < 2; ++i) {
        const int symbol = i == 0 ? 'X' : 'O';
        if (s.type[i] == 0)
            players[i] = std::make_shared<bgf::Player<int>>(s.name[i], symbol, bgf::PlayerType::HUMAN);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(s.name[i], symbol);
    }
    return new GameScreen<int>(Kind::Numerical, s.title, s.rules, std::make_shared<NumericalBoard>(),
                                players, s.back, s.restart);
}

QWidget* buildSus(const Setup& s) {
    return new GameScreen<char>(Kind::Sus, s.title, s.rules, std::make_shared<SUSBoard>(),
        { makePlayer<SUSMinimaxPlayer>(s.type[0], s.name[0], 'S', 'U', 6),
          makePlayer<SUSMinimaxPlayer>(s.type[1], s.name[1], 'U', 'S', 6) }, s.back, s.restart);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QDir::setCurrent(QCoreApplication::applicationDirPath());

    app.setStyleSheet(R"(
        QWidget {
            background-color: #16121e;
            color: #f3effa;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 14px;
        }
        QLabel {
            background: transparent;
        }
        QFrame#card {
            background-color: #231d30;
            border: 1px solid #3b324e;
            border-radius: 14px;
        }
        QFrame#legendTile {
            background-color: #181322;
            border: 1px dashed #483d61;
            border-radius: 11px;
        }
        QLabel#heroTitle {
            font-size: 24px;
            font-weight: 700;
            color: #fdf8f5;
        }
        QLabel#heroSub {
            font-size: 13px;
            color: #b7aec9;
        }
        QLabel#sectionTitle {
            font-size: 16px;
            font-weight: 700;
            color: #f3effa;
        }
        QLabel#hintBox {
            background-color: #14101c;
            border: 1px solid #3b324e;
            border-left: 4px solid #e07a5f;
            border-radius: 10px;
            padding: 12px 14px;
            color: #e4ddf2;
            font-size: 13px;
        }
        QPushButton#gameCard {
            background-color: #181322;
            border: 1px solid #362d4a;
            border-radius: 11px;
            padding: 12px 14px;
            text-align: left;
            font-weight: 600;
            color: #eae4f5;
        }
        QPushButton#gameCard:hover {
            border-color: #e07a5f;
            background-color: #2b223b;
        }
        QPushButton#gameCard[selected="true"] {
            background-color: #e07a5f;
            border: 1px solid #f4a28c;
            color: #16121e;
            font-weight: 700;
        }
        QLineEdit, QComboBox {
            background-color: #14101c;
            border: 1px solid #483d61;
            border-radius: 8px;
            padding: 8px 10px;
            color: #f3effa;
        }
        QLineEdit:focus, QComboBox:focus {
            border-color: #5eead4;
        }
        QComboBox QAbstractItemView {
            background-color: #1b1626;
            color: #f3effa;
            selection-background-color: #e07a5f;
            selection-color: #16121e;
        }
        QPushButton#primaryBtn {
            background-color: #e07a5f;
            color: #16121e;
            border: none;
            border-radius: 10px;
            padding: 12px 18px;
            font-size: 15px;
            font-weight: 700;
        }
        QPushButton#primaryBtn:hover {
            background-color: #ec8d73;
        }
        QPushButton#secondaryBtn {
            background-color: #2f2740;
            color: #f3effa;
            border: 1px solid #483d61;
            border-radius: 10px;
            padding: 9px 16px;
            font-weight: 600;
        }
        QPushButton#secondaryBtn:hover {
            background-color: #3d3354;
            border-color: #5eead4;
        }
        QPushButton#cell {
            background-color: #14101c;
            border: 2px solid #382f4d;
            border-radius: 10px;
            font-size: 24px;
            font-weight: 700;
            color: #f3effa;
        }
        QPushButton#cell:hover {
            border-color: #e07a5f;
            background-color: #1e182b;
        }
        QMessageBox {
            background-color: #231d30;
            color: #f3effa;
        }
    )");

    const std::array<GameInfo, 11> gamesInfo = {{
        {
            "Infinity X-O", "Dynamic",
            "Older marks fade away over time, keeping the board open.",
            "• Play on a 3x3 grid using 'X' and 'O'.\n• Older pieces disappear after a set number of moves.\n• Align three of your marks in a row, column, or diagonal to win."
        },
        {
            "Numerical Tic-Tac-Toe", "1–9",
            "Player 1 uses odd numbers and Player 2 uses even numbers to sum to 15.",
            "• Play on a 3x3 grid.\n• Player 1 places unused odd numbers (1, 3, 5, 7, 9); Player 2 places unused even numbers (2, 4, 6, 8).\n• First to make a line (row, column, or diagonal) summing to 15 wins."
        },
        {
            "Four-by-Four X-O", "Slide",
            "Click one of your pieces, then click an adjacent empty square to slide it.",
            "• Play on a 4x4 grid with starting pieces.\n• Select one of your pieces and move it to an adjacent empty cell (up, down, left, or right).\n• Align three of your marks in a row, column, or diagonal to win."
        },
        {
            "Pyramid X-O", "Pyramid",
            "Align three marks horizontally, vertically, or diagonally on the pyramid.",
            "• Play on a pyramid-shaped board.\n• Take turns placing 'X' or 'O' in empty cells.\n• Form three matching marks in a line (horizontal, vertical, or diagonal) to win."
        },
        {
            "SUS", "S vs U",
            "Player 1 plays 'S' and Player 2 plays 'U'. Form S-U-S sequences to score points.",
            "• Play on a 3x3 grid.\n• Player 1 always places 'S' and Player 2 always places 'U'.\n• Earn a point for each 'S-U-S' sequence formed; highest score when the board fills wins."
        },
        {
            "Four-in-a-row", "Drop",
            "Click any column to drop your mark to the lowest empty row.",
            "• Click a column to drop your mark to the lowest available spot in that column.\n• Connect four of your marks horizontally, vertically, or diagonally to win."
        },
        {
            "Word Tic-Tac-Toe", "Letters",
            "Pick a letter and place it to form a valid 3-letter word from dic.txt.",
            "• Choose a letter and place it on the 3x3 grid.\n• Form a valid word from dic.txt in any row, column, or diagonal to win."
        },
        {
            "Memory Tic-Tac-Toe", "Hidden",
            "Marks appear as '?' during play and reveal when the match ends.",
            "• Marks are hidden as '?' while playing.\n• Align three matching marks to win; all marks are revealed at the end of the game."
        },
        {
            "5x5 X-O", "5x5",
            "Play for 24 moves; whoever forms more 3-in-a-row lines wins.",
            "• Play on a 5x5 grid until 24 moves are made (1 square left).\n• Count how many 3-in-a-row sequences each player has; most sequences wins."
        },
        {
            "Misere Tic-Tac-Toe", "Reverse",
            "Avoid making 3-in-a-row — forcing your opponent to complete it wins.",
            "• Standard 3x3 grid with reverse win condition.\n• Avoid completing three of your marks in a line; if you make three-in-a-row, your opponent wins."
        },
        {
            "Diamond Tic-Tac-Toe", "7x7",
            "Form both a line of 3 and a line of 4 in different directions on the 7x7 diamond.",
            "• Play on a 7x7 diamond grid.\n• Win by simultaneously having a line of 3 and a line of 4 of your marks in two different directions."
        }
    }};

    int selectedRow = 0;

    QStackedWidget window;
    window.setWindowTitle("Board Games Arena — Qt6");

    auto* menu = new QWidget;
    auto* mainLayout = new QVBoxLayout(menu);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    auto* headerCard = new QFrame;
    headerCard->setObjectName("card");
    auto* headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(20, 14, 20, 14);
    headerLayout->setSpacing(4);
    auto* titleLbl = new QLabel("Board Games Arena");
    titleLbl->setObjectName("heroTitle");
    auto* subLbl = new QLabel("Select any of the 11 games, customize player modes, and start playing.");
    subLbl->setObjectName("heroSub");
    headerLayout->addWidget(titleLbl);
    headerLayout->addWidget(subLbl);
    mainLayout->addWidget(headerCard);

    auto* bodyLayout = new QHBoxLayout;
    bodyLayout->setSpacing(16);

    auto* leftCard = new QFrame;
    leftCard->setObjectName("card");
    auto* leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(18, 18, 18, 18);
    leftLayout->setSpacing(12);

    auto* gamesTitle = new QLabel("Select Game (11 Modes)");
    gamesTitle->setObjectName("sectionTitle");
    leftLayout->addWidget(gamesTitle);

    auto* gamesGrid = new QGridLayout;
    gamesGrid->setSpacing(10);

    std::array<QPushButton*, 11> gameButtons{};
    auto* rightCard = new QFrame;
    rightCard->setObjectName("card");
    auto* rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(18, 18, 18, 18);
    rightLayout->setSpacing(14);

    auto* setupHeader = new QHBoxLayout;
    auto* setupTitle = new QLabel("Match Setup");
    setupTitle->setObjectName("sectionTitle");
    auto* swapBtn = new QPushButton("Swap P1 / P2");
    swapBtn->setObjectName("secondaryBtn");
    swapBtn->setCursor(Qt::PointingHandCursor);
    setupHeader->addWidget(setupTitle);
    setupHeader->addStretch();
    setupHeader->addWidget(swapBtn);
    rightLayout->addLayout(setupHeader);

    auto* hintBox = new QLabel;
    hintBox->setObjectName("hintBox");
    hintBox->setWordWrap(true);
    rightLayout->addWidget(hintBox);

    auto* form = new QFormLayout;
    form->setSpacing(12);
    QLineEdit* names[2];
    QComboBox* types[2];
    const QString roleHints[2] = { "P1 (X / S)", "P2 (O / U)" };
    for (int i = 0; i < 2; ++i) {
        names[i] = new QLineEdit(QString("Player %1").arg(i + 1));
        types[i] = new QComboBox;
        form->addRow(QString("%1 Name").arg(roleHints[i]), names[i]);
        form->addRow(QString("%1 Mode").arg(roleHints[i]), types[i]);
    }
    rightLayout->addLayout(form);
    rightLayout->addStretch();

    auto* start = new QPushButton("Start Match");
    start->setObjectName("primaryBtn");
    start->setCursor(Qt::PointingHandCursor);
    rightLayout->addWidget(start);

    QObject::connect(swapBtn, &QPushButton::clicked, [&] {
        const QString tmpName = names[0]->text();
        names[0]->setText(names[1]->text());
        names[1]->setText(tmpName);

        const int tmpIdx = types[0]->currentIndex();
        if (tmpIdx >= 0 && tmpIdx < types[1]->count()) {
            types[0]->setCurrentIndex(types[1]->currentIndex());
            types[1]->setCurrentIndex(tmpIdx);
        }
    });

    auto selectGame = [&](int row) {
        selectedRow = row;
        for (int i = 0; i < 11; ++i) {
            gameButtons[i]->setProperty("selected", i == row);
            gameButtons[i]->style()->unpolish(gameButtons[i]);
            gameButtons[i]->style()->polish(gameButtons[i]);
        }
        for (auto* box : types) {
            const int prevIdx = box->currentIndex();
            box->clear();
            box->addItems({ "Human", "Random Bot" });
            if (row != 1) box->addItem("Smart AI");
            if (prevIdx >= 0 && prevIdx < box->count()) box->setCurrentIndex(prevIdx);
        }
        hintBox->setText("<b>" + gamesInfo[row].name + "</b><br>" + gamesInfo[row].hint);
    };

    for (int i = 0; i < 11; ++i) {
        auto* btn = new QPushButton(QString("%1. %2  •  %3")
            .arg(i + 1)
            .arg(gamesInfo[i].name)
            .arg(gamesInfo[i].tag));
        btn->setObjectName("gameCard");
        btn->setCursor(Qt::PointingHandCursor);
        QObject::connect(btn, &QPushButton::clicked, [&, i] { selectGame(i); });
        gamesGrid->addWidget(btn, i / 2, i % 2);
        gameButtons[i] = btn;
    }

    auto* legendTile = new QFrame;
    legendTile->setObjectName("legendTile");
    auto* legendLayout = new QVBoxLayout(legendTile);
    legendLayout->setContentsMargins(12, 8, 12, 8);
    legendLayout->setSpacing(2);
    auto* legendLbl = new QLabel(
        "<span style='color:#5eead4;font-weight:700;'>X / S</span> mint  •  "
        "<span style='color:#f6bd60;font-weight:700;'>O / U</span> gold<br>"
        "<span style='color:#c084fc;font-weight:600;'>Purple border</span> marks last move"
    );
    legendLbl->setStyleSheet("font-size: 12px; color: #ddd5ec;");
    legendLayout->addWidget(legendLbl);
    gamesGrid->addWidget(legendTile, 5, 1);

    leftLayout->addLayout(gamesGrid);
    leftLayout->addStretch();

    bodyLayout->addWidget(leftCard, 3);
    bodyLayout->addWidget(rightCard, 2);
    mainLayout->addLayout(bodyLayout, 1);

    selectGame(0);

    std::function<void()> launchSelectedGame;
    launchSelectedGame = [&] {
        if (selectedRow == 6 && !QFile::exists("dic.txt"))
            QMessageBox::warning(&window, "Missing file", "dic.txt was not found, so no word can win.");

        Setup s;
        s.title = gamesInfo[selectedRow].name;
        s.rules = gamesInfo[selectedRow].rules;
        for (int i = 0; i < 2; ++i) {
            s.type[i] = types[i]->currentIndex();
            s.name[i] = names[i]->text().trimmed().isEmpty()
                ? ("Player " + std::to_string(i + 1))
                : names[i]->text().toStdString();
        }
        s.back = [&window] {
            QWidget* game = window.currentWidget();
            window.setCurrentIndex(0);
            window.removeWidget(game);
            game->deleteLater();
        };
        s.restart = [&window, &launchSelectedGame] {
            QWidget* oldGame = window.currentWidget();
            launchSelectedGame();
            if (oldGame && oldGame != window.currentWidget()) {
                window.removeWidget(oldGame);
                oldGame->deleteLater();
            }
        };

        QWidget* game = nullptr;
        switch (selectedRow) {
        case 0:  game = build<InfinityBoard, InfinityMinimaxPlayer>(Kind::Standard, s); break;
        case 1:  game = buildNumerical(s); break;
        case 2:  game = build<FourByFourBoard, FourByFourSmartAI>(Kind::Slide, s); break;
        case 3:  game = build<PyramidBoard, PyramidSmartAI>(Kind::Pyramid, s); break;
        case 4:  game = buildSus(s); break;
        case 5:  game = build<FourInARowBoard, FourInARowMinimaxPlayer>(Kind::Column, s); break;
        case 6:  game = build<WordXOBoard, WordXOMinimaxPlayer>(Kind::Word, s, '1', '2'); break;
        case 7:  game = build<MemoryXOBoard, MemoryXOMinimaxPlayer>(Kind::Memory, s); break;
        case 8:  game = build<XO5x5Board, XO5x5MinimaxPlayer>(Kind::Standard, s); break;
        case 9:  game = build<MisereBoard, MisereAIPlayer>(Kind::Misere, s); break;
        case 10: game = build<DiamondBoard, DiamondAIPlayer>(Kind::Standard, s); break;
        }
        if (game) {
            window.addWidget(game);
            window.setCurrentWidget(game);
        }
    };

    QObject::connect(start, &QPushButton::clicked, launchSelectedGame);

    window.addWidget(menu);
    window.resize(940, 620);
    window.show();
    return app.exec();
}