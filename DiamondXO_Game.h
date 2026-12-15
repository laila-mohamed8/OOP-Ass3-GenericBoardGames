#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

class DiamondBoard : public Board<char> {
private:
    static const char blank = ' ';
    static const char blocked = '#';

    bool is_diamond_cell(int r, int c) const;
    bool has_line_of_len(char sym, int len, int required_dir) const;
    bool check_win_condition(char sym) const;

public:
    DiamondBoard();

    bool update_board(const Move<char>& m) override;
    bool undo_move(const Move<char>& m) override;
    bool is_win(const Player<char>& p) const override;
    bool is_draw(const Player<char>& p) const override;
    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char sym) const override;
};

class DiamondAIPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int minimax(Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondAIPlayer(string name, char sym);

    optional<Move<char>> choose_move() override;
};

class DiamondConsoleUI : public ConsoleUI<char> {
public:
    DiamondConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& p) override;
};
