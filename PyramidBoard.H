#pragma once


#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';
    static constexpr char INVALID = ' ';
    static constexpr int PYRAMID_CELLS = 9;
    using Pos = std::pair<int, int>;

    static const std::array<std::array<Pos, 3>, 7>& win_lines() {
        static const std::array<std::array<Pos, 3>, 7> lines = {{
            {Pos{1, 1}, Pos{1, 2}, Pos{1, 3}},
            {Pos{2, 0}, Pos{2, 1}, Pos{2, 2}},
            {Pos{2, 1}, Pos{2, 2}, Pos{2, 3}},
            {Pos{2, 2}, Pos{2, 3}, Pos{2, 4}},
            {Pos{0, 2}, Pos{1, 2}, Pos{2, 2}},
            {Pos{0, 2}, Pos{1, 1}, Pos{2, 0}},
            {Pos{0, 2}, Pos{1, 3}, Pos{2, 4}}
        }};
        return lines;
    }

    bool is_pyramid_cell(int r, int c) const {
        return (r == 0 && c == 2) ||
               (r == 1 && c >= 1 && c <= 3) ||
               (r == 2 && c >= 0 && c <= 4);
    }

    bool has_three(char s) const {
        for (const auto& l : win_lines()) {
            if (board[l[0].first][l[0].second] == s &&
                board[l[1].first][l[1].second] == s &&
                board[l[2].first][l[2].second] == s) {
                return true;
            }
        }
        return false;
    }

public:
    PyramidBoard() : bgf::Board<char>(3, 5, INVALID) {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (is_pyramid_cell(r, c)) board[r][c] = BLANK;
            }
        }
    }

    bool update_board(const bgf::Move<char>& move) override {
        int r = move.get_x(), c = move.get_y();
        if (!is_pyramid_cell(r, c) || board[r][c] != BLANK) return false;
        board[r][c] = move.get_symbol();
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return has_three(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>&) const override {
        return !has_three('X') && !has_three('O') && n_moves >= PYRAMID_CELLS;
    }

    std::vector<bgf::Move<char>> get_valid_moves(char sym) const override {
        std::vector<bgf::Move<char>> moves;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (is_pyramid_cell(r, c) && board[r][c] == BLANK) {
                    moves.emplace_back(r, c, sym);
                }
            }
        }
        return moves;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<PyramidBoard>(*this);
    }
};

class PyramidSmartAI : public bgf::Player<char> {
private:
    static constexpr int WIN_SCORE = 100;
    static constexpr int LOSE_SCORE = -100;
    static constexpr int INF_SCORE = 10000;
    static constexpr int INITIAL_DEPTH = 0;

    char opp() const { return (get_symbol() == 'X') ? 'O' : 'X'; }

    int minimax(const bgf::Board<char>& st, int depth, bool max_turn) const {
        bgf::Player<char> ai("AI", get_symbol(), bgf::PlayerType::AI);
        bgf::Player<char> pl("PL", opp(), bgf::PlayerType::HUMAN);

        if (st.is_win(ai)) return WIN_SCORE - depth;
        if (st.is_win(pl)) return depth + LOSE_SCORE;
        if (st.is_draw(ai)) return 0;

        auto moves = st.get_valid_moves(max_turn ? get_symbol() : opp());
        if (moves.empty()) return 0;

        int best = max_turn ? -INF_SCORE : INF_SCORE;
        for (const auto& m : moves) {
            auto copy = st.clone();
            if (!copy || !copy->update_board(m)) continue;
            int score = minimax(*copy, depth + 1, !max_turn);
            best = max_turn ? std::max(best, score) : std::min(best, score);
        }
        return best;
    }

public:
    PyramidSmartAI(std::string name, char sym)
        : bgf::Player<char>(std::move(name), sym, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr) return std::nullopt;
        auto moves = boardPtr->get_valid_moves(get_symbol());
        if (moves.empty()) return std::nullopt;

        int best_score = -INF_SCORE;
        auto best_move = moves.front();
        for (const auto& m : moves) {
            auto copy = boardPtr->clone();
            if (!copy || !copy->update_board(m)) continue;
            int score = minimax(*copy, INITIAL_DEPTH, false);
            if (score > best_score) {
                best_score = score;
                best_move = m;
            }
        }
        return best_move;
    }
};