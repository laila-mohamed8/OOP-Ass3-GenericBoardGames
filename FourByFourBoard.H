#pragma once


#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';
    static constexpr int MAX_MOVES = 60;
    using Pos = std::pair<int, int>;

    static std::vector<std::array<Pos, 3>> build_winning_lines() {
        std::vector<std::array<Pos, 3>> lines;

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c <= 1; ++c) {
                lines.push_back({Pos{r, c}, Pos{r, c + 1}, Pos{r, c + 2}});
            }
        }

        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r <= 1; ++r) {
                lines.push_back({Pos{r, c}, Pos{r + 1, c}, Pos{r + 2, c}});
            }
        }

        for (int r = 0; r <= 1; ++r) {
            for (int c = 0; c <= 1; ++c) {
                lines.push_back({Pos{r, c}, Pos{r + 1, c + 1}, Pos{r + 2, c + 2}});
            }
        }

        for (int r = 0; r <= 1; ++r) {
            for (int c = 2; c < 4; ++c) {
                lines.push_back({Pos{r, c}, Pos{r + 1, c - 1}, Pos{r + 2, c - 2}});
            }
        }

        return lines;
    }

    static const std::vector<std::array<Pos, 3>>& winning_lines() {
        static const std::vector<std::array<Pos, 3>> lines = build_winning_lines();
        return lines;
    }

    bool has_three(char s) const {
        for (const auto& line : winning_lines()) {
            if (board[line[0].first][line[0].second] == s &&
                board[line[1].first][line[1].second] == s &&
                board[line[2].first][line[2].second] == s) {
                return true;
            }
        }
        return false;
    }

public:
    FourByFourBoard() : bgf::Board<char>(4, 4, BLANK) {
        board[0] = {'O', 'X', 'O', 'X'};
        board[3] = {'X', 'O', 'X', 'O'};
    }

    bool update_board(const bgf::Move<char>& move) override {
        if (!move.has_origin() || !move.get_from_x() || !move.get_from_y()) return false;

        int fr = *move.get_from_x(), fc = *move.get_from_y();
        int tr = move.get_x(), tc = move.get_y();
        char sym = move.get_symbol();

        if (!in_bounds(fr, fc) || !in_bounds(tr, tc)) return false;
        if (board[fr][fc] != sym || board[tr][tc] != BLANK) return false;
        if (std::abs(fr - tr) + std::abs(fc - tc) != 1) return false;

        board[tr][tc] = sym;
        board[fr][fc] = BLANK;
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return has_three(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        if (has_three('X') || has_three('O')) return false;
        char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
        if (get_valid_moves(opp).empty()) return true;
        return n_moves >= MAX_MOVES;
    }

    std::vector<bgf::Move<char>> get_valid_moves(char sym) const override {
        std::vector<bgf::Move<char>> moves;
        const int dr[4] = {-1, 1, 0, 0};
        const int dc[4] = {0, 0, -1, 1};

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (board[r][c] != sym) continue;
                for (int k = 0; k < 4; ++k) {
                    int nr = r + dr[k];
                    int nc = c + dc[k];
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        moves.emplace_back(nr, nc, sym, r, c);
                    }
                }
            }
        }
        return moves;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<FourByFourBoard>(*this);
    }
};

class FourByFourSmartAI : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 3;
    static constexpr int WIN_SCORE = 100;
    static constexpr int LOSE_SCORE = -100;
    static constexpr int INF_SCORE = 10000;
    static constexpr int MOBILITY_WEIGHT = 2;

    char opp() const { return (get_symbol() == 'X') ? 'O' : 'X'; }

    int evaluate(const bgf::Board<char>& st) const {
        int my_moves = static_cast<int>(st.get_valid_moves(get_symbol()).size());
        int opp_moves = static_cast<int>(st.get_valid_moves(opp()).size());
        return (my_moves - opp_moves) * MOBILITY_WEIGHT;
    }

    int minimax(const bgf::Board<char>& st, int depth, bool max_turn) const {
        bgf::Player<char> ai("AI", get_symbol(), bgf::PlayerType::AI);
        bgf::Player<char> pl("PL", opp(), bgf::PlayerType::HUMAN);

        if (st.is_win(ai)) return WIN_SCORE + depth;
        if (st.is_win(pl)) return LOSE_SCORE - depth;
        if (depth == 0) return evaluate(st);

        auto moves = st.get_valid_moves(max_turn ? get_symbol() : opp());
        if (moves.empty()) return evaluate(st);

        int best = max_turn ? -INF_SCORE : INF_SCORE;
        for (const auto& m : moves) {
            auto copy = st.clone();
            if (!copy || !copy->update_board(m)) continue;
            int score = minimax(*copy, depth - 1, !max_turn);
            best = max_turn ? std::max(best, score) : std::min(best, score);
        }
        return best;
    }

public:
    FourByFourSmartAI(std::string name, char sym)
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
            int score = minimax(*copy, MAX_DEPTH, false);
            if (score > best_score) {
                best_score = score;
                best_move = m;
            }
        }
        return best_move;
    }
};