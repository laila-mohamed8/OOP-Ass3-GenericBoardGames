#pragma once

#include "BoardGame_Framework.h"
#include "PyramidBoard.h"
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class PyramidUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char sym) {
        std::string name = prompt_player_name(label);
        bgf::PlayerType t = prompt_player_type(label);
        if (t == bgf::PlayerType::AI) return std::make_shared<PyramidSmartAI>(name, sym);
        if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }

public:
    explicit PyramidUI(int width = 2) : bgf::ConsoleUI<char>(width) {}

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
        if (matrix.size() < 3 || matrix[0].size() < 5) return;
        std::cout << "\n\n";

        std::cout<<"   "<<"0"<< "    "<< "1" << "    "
                 << "2" << "    "
                 << "3" << "    "
                 << "4" << "\n\n";

        
        std::cout<<"0"<<" " << "           " << matrix[0][2] << "\n\n";
                 
        std::cout<<"1"<<" " << "      " << matrix[1][1]
                  << "    " << matrix[1][2]
                  << "    " << matrix[1][3] << "\n\n";
 
        std::cout << "2" <<" "<<" " << matrix[2][0]
                  << "    " << matrix[2][1]
                  << "    " << matrix[2][2]
                  << "    " << matrix[2][3]
                  << "    " << matrix[2][4] << "\n\n";
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        return {create_player("Player 1 [X]", 'X'), create_player("Player 2 [O]", 'O')};
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int r, c;
        std::cout << player.get_name() << " [" << player.get_symbol()
                  << "] (row 0-2, col 0-4): ";
        if (!(std::cin >> r >> c)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(r, c, player.get_symbol());
    }
};