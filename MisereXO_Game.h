#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

class MisereBoard : public Board<char> {
private:
    static const char blank = ' ';

    bool check_three(char sym) const;

public:
    MisereBoard();

    bool update_board(const Move<char>& m) override;
    bool is_win(const Player<char>& p) const override;
    bool is_draw(const Player<char>& p) const override;
    vector<Move<char>> get_valid_moves(char sym) const override;
    std::unique_ptr<Board<char>> clone() const override;
};

class MisereAIPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    MisereAIPlayer(string name, char sym);

    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereConsoleUI : public ConsoleUI<char> {
public:
    MisereConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& p) override;
};
