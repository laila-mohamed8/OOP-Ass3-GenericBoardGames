#pragma once

#include "BoardGame_Framework.h"
#include "FourByFourBoard.h"
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>

class FourByFourUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char sym) {
        std::string name = prompt_player_name(label);
        bgf::PlayerType t = prompt_player_type(label);
        if (t == bgf::PlayerType::AI) return std::make_shared<FourByFourSmartAI>(name, sym);
        if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }

public:
    explicit FourByFourUI(int width = 2) : bgf::ConsoleUI<char>(width) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        return {create_player("Player 1 [X]", 'X'), create_player("Player 2 [O]", 'O')};
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int fr, fc, tr, tc;
        std::cout << player.get_name() << " [" << player.get_symbol()
                  << "] (from_r from_c to_r to_c): ";
        if (!(std::cin >> fr >> fc >> tr >> tc)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(tr, tc, player.get_symbol(), fr, fc);
    }
};