#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalUI : public bgf::ConsoleUI<int> {
private:
    bgf::PlayerType ask_player_type(const std::string& label) {
        int choice = 0;
        while (true) {
            std::cout << "Select type for " << label << ":\n"
                      << "  1. Human\n"
                      << "  2. Random Computer\n"
                      << "Choice: ";

            if (std::cin >> choice && (choice == 1 || choice == 2)) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return (choice == 1) ? bgf::PlayerType::HUMAN : bgf::PlayerType::RANDOM;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Please enter 1 or 2.\n";
        }
    }

    std::shared_ptr<bgf::Player<int>> create_player(const std::string& name,
                                                    int symbol,
                                                    bgf::PlayerType type) {
        switch (type) {
            case bgf::PlayerType::RANDOM:
            case bgf::PlayerType::AI:
                return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);

            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    }

public:
    explicit NumericalUI(int width = 3) : bgf::ConsoleUI<int>(width) {}

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override {
        if (matrix.empty() || matrix[0].empty()) {
            return;
        }

        int num_rows = static_cast<int>(matrix.size());
        int num_cols = static_cast<int>(matrix[0].size());

        std::cout << "\n    ";
        for (int j = 0; j < num_cols; ++j) {
            std::cout << std::setw(cell_width + 1) << j;
        }
        std::cout << "\n   " << std::string((cell_width + 2) * num_cols, '-') << "\n";

        for (int i = 0; i < num_rows; ++i) {
            std::cout << std::setw(2) << i << " |";
            for (int j = 0; j < num_cols; ++j) {
                if (matrix[i][j] == 0) {
                    std::cout << std::setw(cell_width) << '.' << " |";
                } else {
                    std::cout << std::setw(cell_width) << matrix[i][j] << " |";
                }
            }
            std::cout << "\n   " << std::string((cell_width + 2) * num_cols, '-') << "\n";
        }
        std::cout << std::endl;
    }

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override {
        std::string name1 = prompt_player_name("Player 1 [X] (Odd: 1, 3, 5, 7, 9)");
        bgf::PlayerType type1 = ask_player_type("Player 1 [X]");

        std::string name2 = prompt_player_name("Player 2 [O] (Even: 2, 4, 6, 8)");
        bgf::PlayerType type2 = ask_player_type("Player 2 [O]");

        auto p1 = create_player(name1, static_cast<int>('X'), type1);
        auto p2 = create_player(name2, static_cast<int>('O'), type2);

        return { p1, p2 };
    }

    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override {
        int x = 0;
        int y = 0;
        int num = 0;

        bool is_x = (player.get_symbol() == static_cast<int>('X'));
        std::string marker = is_x ? "X" : "O";
        std::string allowed_hint = is_x
            ? "odd: 1, 3, 5, 7, 9"
            : "even: 2, 4, 6, 8";

        std::cout << player.get_name() << " [" << marker << "] (" << allowed_hint
                  << ") - enter row (0-2), col (0-2), and number: ";

        if (!(std::cin >> x >> y >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }

        return bgf::Move<int>(x, y, num);
    }
};