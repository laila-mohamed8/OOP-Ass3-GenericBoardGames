#pragma once
 
#include "BoardGame_Framework.h"
#include <cstdlib>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <deque>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::deque<bgf::Move<char>> move_history;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(const bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;
    const int MAX_DEPTH = 9;
public:
    InfinityMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityUI : public bgf::ConsoleUI<char> {
public:
    InfinityUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};