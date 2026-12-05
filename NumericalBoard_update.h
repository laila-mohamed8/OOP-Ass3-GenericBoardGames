#pragma once

#include "BoardGame_Framework.h"
#include <set>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    std::set<int> used_numbers;

    int pick_available_number(bool need_odd) const {
        for (int candidate = (need_odd ? 1 : 2); candidate <= 9; candidate += 2) {
            if (used_numbers.count(candidate) == 0)
                return candidate;
        }
        return -1;
    }

    bool pick_first_empty_cell(int& out_x, int& out_y) const {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                if (board[r][c] == 0) {
                    out_x = r;
                    out_y = c;
                    return true;
                }
            }
        }
        return false;
    }

public:
    NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

    bool update_board(const bgf::Move<int>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        int num = move.get_symbol();

        bool is_first_player_turn = (n_moves % 2 == 0);

        if (num < 1 || num > 9) {
            num = pick_available_number(is_first_player_turn);
            if (num == -1)
                return false;

            if (!in_bounds(x, y) || board[x][y] != 0) {
                if (!pick_first_empty_cell(x, y))
                    return false;
            }
        }
        else {
            if (!in_bounds(x, y) || board[x][y] != 0)
                return false;

            if (used_numbers.count(num) > 0)
                return false;

            bool is_odd = (num % 2 != 0);
            if (is_first_player_turn != is_odd)
                return false;
        }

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

    std::vector<bgf::Move<int>> get_valid_moves(int /*symbol*/) const override {
        std::vector<bgf::Move<int>> moves;
        bool is_first_player_turn = (n_moves % 2 == 0);

        std::vector<int> allowed_nums;
        for (int candidate = (is_first_player_turn ? 1 : 2); candidate <= 9; candidate += 2) {
            if (used_numbers.count(candidate) == 0) {
                allowed_nums.push_back(candidate);
            }
        }

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                if (board[r][c] == 0) {
                    for (int num : allowed_nums) {
                        moves.emplace_back(r, c, num);
                    }
                }
            }
        }
        return moves;
    }
};
