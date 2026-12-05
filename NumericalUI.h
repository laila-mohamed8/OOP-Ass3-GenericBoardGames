#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalUI : public bgf::ConsoleUI<int> {
private:
    bgf::PlayerType ask_type(const std::string& label) {
        int ch = 0;
        while (true) {
            std::cout << "Type for " << label << " (1: Human, 2: Random): ";
            if (std::cin >> ch && (ch == 1 || ch == 2)) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return (ch == 1) ? bgf::PlayerType::HUMAN : bgf::PlayerType::RANDOM;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }

    std::shared_ptr<bgf::Player<int>> make_player(const std::string& name, int sym, bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI) {
            return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
        }
        return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
    }

public:
    explicit NumericalUI(int width = 3) : bgf::ConsoleUI<int>(width) {}

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override {
        std::cout << "\n";
        for (const auto& row : matrix) {
            for (int val : row) {
                if (val == 0) {
                    std::cout << ". ";
                } else {
                    std::cout << val << " ";
                }
            }
            std::cout << "\n";
        }
        std::cout << "\n";
    }

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override {
        std::string n1 = prompt_player_name("Player 1 [X] (Odd: 1,3,5,7,9)");
        auto t1 = ask_type("Player 1 [X]");

        std::string n2 = prompt_player_name("Player 2 [O] (Even: 2,4,6,8)");
        auto t2 = ask_type("Player 2 [O]");

        return {
            make_player(n1, static_cast<int>('X'), t1),
            make_player(n2, static_cast<int>('O'), t2)
        };
    }

    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override {
        int x = 0, y = 0, num = 0;
        bool is_x = (player.get_symbol() == static_cast<int>('X'));

        std::cout << player.get_name() << " [" << (is_x ? "X" : "O") << "] ("
                  << (is_x ? "odd: 1,3,5,7,9" : "even: 2,4,6,8")
                  << ") - row col num: ";

        if (!(std::cin >> x >> y >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<int>(x, y, num);
    }
};
