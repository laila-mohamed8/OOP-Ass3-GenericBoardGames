#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "InfinityXO_Game.h"
#include "XO5x5_Game.h"
#include "WordXO_Game.h"
#include "MemoryXO_Game.h"
#include "NumericalBoard_update.h"
#include "NumericalUI.h"
#include "FourByFourBoard.h"
#include "FourByFourUI.h"
#include "PyramidBoard.h"
#include "PyramidUI.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"
#include <memory>
#include <iostream>
#include <limits>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_infinity_xo() {
    auto ui = std::make_shared<InfinityUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word_xo() {
    auto ui = std::make_shared<WordXOConsoleUI>();
    auto board = std::make_shared<WordXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_5x5_xo(){
    auto ui = std::make_shared<XO5x5ConsoleUI>();
    auto board = std::make_shared<XO5x5Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Memory_XO() {
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical_xo() {
    auto ui = std::make_shared<NumericalUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    auto ui = std::make_shared<FourByFourUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid_xo() {
    auto ui = std::make_shared<PyramidUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<SUSUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere_xo() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond_xo() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Infinity X-O (3x3)\n"
            << "3. Numerical Tic-Tac-Toe (3x3)\n"
            << "4. Four-by-Four X-O (4x4)\n"
            << "5. Pyramid X-O (Pyramid)\n"
            << "6. SUS (3x3)\n"
            << "7. Four-in-a-row (6x7)\n"
            << "8. Word Tic-Tac-Toe (3x3)\n"
            << "9. Memory Tic-Tac-Toe (3x3)\n"
            << "10. 5x5 X-O (5x5)\n"
            << "11. Misere Tic-Tac-Toe (3x3)\n"
            << "12. Diamond Tic-Tac-Toe (5x5)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;

        case 2:
            play_infinity_xo();
            break;

        case 3:
            play_numerical_xo();
            break;

        case 4:
            play_four_by_four();
            break;

        case 5:
            play_pyramid_xo();
            break;

        case 6:
            play_sus();
            break;

        case 7:
            play_four_in_a_row();
            break;

        case 8:
            play_word_xo();
            break;

        case 9:
            play_Memory_XO();
            break;

        case 10:
            play_5x5_xo();
            break;

        case 11:
            play_misere_xo();
            break;

        case 12:
            play_diamond_xo();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
