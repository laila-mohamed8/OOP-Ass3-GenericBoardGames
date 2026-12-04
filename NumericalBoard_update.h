#pragma once

#include "BoardGame_Framework.h"
#include <set>

class NumericalBoard : public bgf::Board<int> {
private:
    std::set<int> used_numbers;

public:
    NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

    bool update_board(const bgf::Move<int>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        int num = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != 0)
            return false;

        if (num < 1 || num > 9 || used_numbers.count(num) > 0)
            return false;

        bool is_first_player_turn = (n_moves % 2 == 0);
        bool is_odd = (num % 2 != 0);
        if (is_first_player_turn != is_odd)
            return false;

        board[x][y] = num;
        used_numbers.insert(num);
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<int>& player) const override {
        (void)player;

        auto line_sum_is_15 = [](int a, int b, int c) {
            return a != 0 && b != 0 && c != 0 && (a + b + c == 15);
        };

        for (int i = 0; i < 3; ++i) {
            if (line_sum_is_15(board[i][0], board[i][1], board[i][2]))
                return true;

            if (line_sum_is_15(board[0][i], board[1][i], board[2][i]))
                return true;
        }

        if (line_sum_is_15(board[0][0], board[1][1], board[2][2]))
            return true;

        if (line_sum_is_15(board[0][2], board[1][1], board[2][0]))
            return true;

        return false;
    }

    bool is_draw(const bgf::Player<int>& player) const override {
        return !is_win(player) && n_moves >= 9;
    }
};