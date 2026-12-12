#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int score_p1 = 0; 
    int score_p2 = 0;  

    int count_total_sus() const {
        int total = 0;
        auto is_sus = [](char a, char b, char c) {
            return a == 'S' && b == 'U' && c == 'S';
        };

        for (int i = 0; i < 3; ++i) {
            if (is_sus(board[i][0], board[i][1], board[i][2])) ++total;
            if (is_sus(board[0][i], board[1][i], board[2][i])) ++total;
        }
        if (is_sus(board[0][0], board[1][1], board[2][2])) ++total;
        if (is_sus(board[0][2], board[1][1], board[2][0])) ++total;

        return total;
    }

public:
    SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

    int get_score_p1() const { return score_p1; }
    int get_score_p2() const { return score_p2; }

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

        if (!in_bounds(x, y) || board[x][y] != BLANK) 
            return false;
        
        if (sym != 'S' && sym != 'U') 
            return false;

        int before = count_total_sus();
        board[x][y] = sym;
        int after = count_total_sus();

        int gained = after - before;
        if (n_moves % 2 == 0) 
            score_p1 += gained;
        else 
            score_p2 += gained;

        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        (void)player;
        if (n_moves < 9) return false;
        return score_p1 > score_p2;
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        (void)player;
        if (n_moves < 9) return false;
        return score_p2 > score_p1;
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        (void)player;
        return n_moves >= 9 && (score_p1 == score_p2);
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<SUSBoard>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
        if (sym != 'S' && sym != 'U') return moves;

        moves.reserve(9);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                if (board[r][c] == BLANK)
                    moves.emplace_back(r, c, sym);
            }
        }
        return moves;
    }
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char ai_symbol;
    char opp_symbol;
    int max_depth;

    static int score_diff_for_mover(const SUSBoard& b, int mover_is_p1) {
        int diff = b.get_score_p1() - b.get_score_p2();
        return mover_is_p1 ? diff : -diff;
    }

    int minimax(const SUSBoard& state, int depth, int alpha, int beta, bool maximizing) const {
        if (state.get_n_moves() >= 9 || depth >= max_depth) {
            bool ai_is_p1 = (state.get_n_moves() % 2 == 0) ? maximizing : !maximizing;
            int raw_diff = ai_is_p1
                ? (state.get_score_p1() - state.get_score_p2())
                : (state.get_score_p2() - state.get_score_p1());
            return raw_diff * 100;
        }

        char turn_sym = maximizing ? ai_symbol : opp_symbol;
        auto moves = state.get_valid_moves(turn_sym);
        if (moves.empty()) return 0;

        if (maximizing) {
            int best = std::numeric_limits<int>::min();
            for (const auto& m : moves) {
                auto next_ptr = state.clone();
                auto* next_sus = dynamic_cast<SUSBoard*>(next_ptr.get());
                if (!next_sus) continue;

                int before_p1 = next_sus->get_score_p1();
                int before_p2 = next_sus->get_score_p2();
                int mover_idx = next_sus->get_n_moves() % 2;

                if (!next_sus->update_board(m)) continue;

                int gained_now = (mover_idx == 0)
                    ? (next_sus->get_score_p1() - before_p1)
                    : (next_sus->get_score_p2() - before_p2);

                int val = gained_now * 10 + minimax(*next_sus, depth + 1, alpha, beta, false);
                best = std::max(best, val);
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;
            }
            return (best == std::numeric_limits<int>::min()) ? 0 : best;
        } else {
            int best = std::numeric_limits<int>::max();
            for (const auto& m : moves) {
                auto next_ptr = state.clone();
                auto* next_sus = dynamic_cast<SUSBoard*>(next_ptr.get());
                if (!next_sus) continue;

                int before_p1 = next_sus->get_score_p1();
                int before_p2 = next_sus->get_score_p2();
                int mover_idx = next_sus->get_n_moves() % 2;

                if (!next_sus->update_board(m)) continue;

                int gained_now = (mover_idx == 0)
                    ? (next_sus->get_score_p1() - before_p1)
                    : (next_sus->get_score_p2() - before_p2);

                int val = -gained_now * 10 + minimax(*next_sus, depth + 1, alpha, beta, true);
                best = std::min(best, val);
                beta = std::min(beta, best);
                if (beta <= alpha) break;
            }
            return (best == std::numeric_limits<int>::max()) ? 0 : best;
        }
    }

public:
    SUSMinimaxPlayer(std::string name, char symbol, char opponent_sym = 'U', int depth = 6)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
          ai_symbol(static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)))),
          opp_symbol(static_cast<char>(std::toupper(static_cast<unsigned char>(opponent_sym)))),
          max_depth(depth) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* base_board = this->get_board_ptr();
        const auto* sus_board = dynamic_cast<const SUSBoard*>(base_board);
        if (!sus_board) return std::nullopt;

        auto moves = sus_board->get_valid_moves(this->symbol);
        if (moves.empty()) return std::nullopt;

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<char>> best_move = moves.front();
        int alpha = std::numeric_limits<int>::min();
        int beta = std::numeric_limits<int>::max();

        for (const auto& m : moves) {
            auto next_ptr = sus_board->clone();
            auto* next_sus = dynamic_cast<SUSBoard*>(next_ptr.get());
            if (!next_sus) continue;

            int before_p1 = next_sus->get_score_p1();
            int before_p2 = next_sus->get_score_p2();
            int mover_idx = next_sus->get_n_moves() % 2;

            if (!next_sus->update_board(m)) continue;

            int gained_now = (mover_idx == 0)
                ? (next_sus->get_score_p1() - before_p1)
                : (next_sus->get_score_p2() - before_p2);

            int score = gained_now * 10 + minimax(*next_sus, 1, alpha, beta, false);
            if (score > best_score) {
                best_score = score;
                best_move = m;
            }
            alpha = std::max(alpha, best_score);
        }

        return best_move;
    }
};

class SUSUI : public bgf::ConsoleUI<char> {
private:
    char ask_letter(const std::string& label, char default_letter) {
        char ch = default_letter;
        std::cout << "Choose fixed letter for " << label << " (S or U) [default " << default_letter << "]: ";
        std::string line;
        std::getline(std::cin >> std::ws, line);
        if (!line.empty()) {
            char c = static_cast<char>(std::toupper(static_cast<unsigned char>(line[0])));
            if (c == 'S' || c == 'U') {
                ch = c;
            }
        }
        return ch;
    }

public:
    SUSUI() : bgf::ConsoleUI<char>(3) {}

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
        if (matrix.empty() || matrix[0].empty()) return;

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
                char c = (matrix[i][j] == ' ') ? '.' : matrix[i][j];
                std::cout << std::setw(cell_width) << c << " |";
            }
            std::cout << "\n   " << std::string((cell_width + 2) * num_cols, '-') << "\n";
        }
        std::cout << std::endl;
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::string name1 = prompt_player_name("Player 1");
        char sym1 = ask_letter(name1, 'S');
        bgf::PlayerType type1 = prompt_player_type(name1);

        char default_sym2 = (sym1 == 'S') ? 'U' : 'S';
        std::string name2 = prompt_player_name("Player 2");
        char sym2 = ask_letter(name2, default_sym2);
        bgf::PlayerType type2 = prompt_player_type(name2);

        auto make_p = [&](const std::string& n, char s, char opp, bgf::PlayerType t)
            -> std::shared_ptr<bgf::Player<char>> {
            switch (t) {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                case bgf::PlayerType::AI:
                    return std::make_shared<SUSMinimaxPlayer>(n, s, opp, 6);
                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        };

        return {
            make_p(name1, sym1, sym2, type1),
            make_p(name2, sym2, sym1, type2)
        };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x = 0;
        int y = 0;
        std::cout << "\n" << player.get_name() << " (fixed letter: " << player.get_symbol()
                  << "), enter row and col (0 to 2): ";

        while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter row and col between 0 and 2: ";
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
};