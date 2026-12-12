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

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;

    int find_lowest_empty_row(int col) const {
        if (col < 0 || col >= columns) return -1;
        for (int r = rows - 1; r >= 0; --r) {
            if (board[r][col] == BLANK) {
                return r;
            }
        }
        return -1;
    }

    bool has_four_from(int r, int c, int dr, int dc, char sym) const {
        for (int k = 0; k < 4; ++k) {
            int nr = r + k * dr;
            int nc = c + k * dc;
            if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
                return false;
            }
        }
        return true;
    }

public:
    FourInARowBoard() : bgf::Board<char>(ROWS, COLS, BLANK) {}

    int get_lowest_row(int col) const {
        return find_lowest_empty_row(col);
    }

    bool update_board(const bgf::Move<char>& move) override {
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
        if (sym != 'X' && sym != 'O') {
            return false;
        }

        int col = move.get_y();
        int target_row = find_lowest_empty_row(col);
        if (target_row == -1) {
            col = move.get_x();
            target_row = find_lowest_empty_row(col);
        }

        if (target_row == -1) {
            return false;
        }

        board[target_row][col] = sym;
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
        const int dirs[4][2] = {
            {0, 1},    
            {1, 0},   
            {1, 1},    
            {-1, 1}   
        };

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                if (board[r][c] != sym) continue;
                for (const auto& d : dirs) {
                    if (has_four_from(r, c, d[0], d[1], sym)) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        if (is_win(player)) return false;
        return n_moves >= rows * columns;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<FourInARowBoard>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
        moves.reserve(columns);

        for (int c = 0; c < columns; ++c) {
            int r = find_lowest_empty_row(c);
            if (r != -1) {
                moves.emplace_back(r, c, sym);
            }
        }
        return moves;
    }
};

class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    char ai_sym;
    char opp_sym;
    int max_depth;

    static int count_window_score(char a, char b, char c, char d, char ai, char opp) {
        int ai_cnt = (a == ai) + (b == ai) + (c == ai) + (d == ai);
        int opp_cnt = (a == opp) + (b == opp) + (c == opp) + (d == opp);

        if (ai_cnt == 4) return 100000;
        if (opp_cnt == 4) return -100000;
        if (ai_cnt > 0 && opp_cnt > 0) return 0; // Blocked line

        if (ai_cnt == 3) return 50;
        if (ai_cnt == 2) return 10;
        if (opp_cnt == 3) return -60;  
        if (opp_cnt == 2) return -10;
        return 0;
    }

    int evaluate(const FourInARowBoard& b) const {
        const auto& m = b.get_board_matrix();
        int score = 0;

        int center_col = b.get_columns() / 2;
        for (int r = 0; r < b.get_rows(); ++r) {
            if (m[r][center_col] == ai_sym) score += 6;
            else if (m[r][center_col] == opp_sym) score -= 6;
        }

        for (int r = 0; r < b.get_rows(); ++r) {
            for (int c = 0; c <= b.get_columns() - 4; ++c) {
                score += count_window_score(m[r][c], m[r][c + 1], m[r][c + 2], m[r][c + 3], ai_sym, opp_sym);
            }
        }

        for (int r = 0; r <= b.get_rows() - 4; ++r) {
            for (int c = 0; c < b.get_columns(); ++c) {
                score += count_window_score(m[r][c], m[r + 1][c], m[r + 2][c], m[r + 3][c], ai_sym, opp_sym);
            }
        }

        for (int r = 0; r <= b.get_rows() - 4; ++r) {
            for (int c = 0; c <= b.get_columns() - 4; ++c) {
                score += count_window_score(m[r][c], m[r + 1][c + 1], m[r + 2][c + 2], m[r + 3][c + 3], ai_sym, opp_sym);
            }
        }

        for (int r = 3; r < b.get_rows(); ++r) {
            for (int c = 0; c <= b.get_columns() - 4; ++c) {
                score += count_window_score(m[r][c], m[r - 1][c + 1], m[r - 2][c + 2], m[r - 3][c + 3], ai_sym, opp_sym);
            }
        }

        return score;
    }

    int minimax(const FourInARowBoard& state, int depth, int alpha, int beta, bool maximizing) const {
        bgf::Player<char> ai_p("AI", ai_sym, bgf::PlayerType::AI);
        bgf::Player<char> opp_p("OPP", opp_sym, bgf::PlayerType::HUMAN);

        if (state.is_win(ai_p)) return 100000 - depth * 10;
        if (state.is_win(opp_p)) return -100000 + depth * 10;
        if (state.is_draw(ai_p) || depth >= max_depth) {
            return evaluate(state);
        }

        char sym = maximizing ? ai_sym : opp_sym;
        auto moves = state.get_valid_moves(sym);
        if (moves.empty()) return 0;

        if (maximizing) {
            int best = std::numeric_limits<int>::min();
            for (const auto& mv : moves) {
                auto next_ptr = state.clone();
                auto* next_b = dynamic_cast<FourInARowBoard*>(next_ptr.get());
                if (!next_b || !next_b->update_board(mv)) continue;

                int val = minimax(*next_b, depth + 1, alpha, beta, false);
                best = std::max(best, val);
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        } else {
            int best = std::numeric_limits<int>::max();
            for (const auto& mv : moves) {
                auto next_ptr = state.clone();
                auto* next_b = dynamic_cast<FourInARowBoard*>(next_ptr.get());
                if (!next_b || !next_b->update_board(mv)) continue;

                int val = minimax(*next_b, depth + 1, alpha, beta, true);
                best = std::min(best, val);
                beta = std::min(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }
    }

public:
    FourInARowMinimaxPlayer(std::string name, char symbol, int depth = 5)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
          ai_sym(static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)))),
          opp_sym((ai_sym == 'X') ? 'O' : 'X'),
          max_depth(depth) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* base_b = this->get_board_ptr();
        const auto* b = dynamic_cast<const FourInARowBoard*>(base_b);
        if (!b) return std::nullopt;

        auto moves = b->get_valid_moves(this->symbol);
        if (moves.empty()) return std::nullopt;

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<char>> best_move = moves.front();
        int alpha = std::numeric_limits<int>::min();
        int beta = std::numeric_limits<int>::max();

        for (const auto& mv : moves) {
            auto next_ptr = b->clone();
            auto* next_b = dynamic_cast<FourInARowBoard*>(next_ptr.get());
            if (!next_b || !next_b->update_board(mv)) continue;

            int score = minimax(*next_b, 1, alpha, beta, false);
            if (score > best_score) {
                best_score = score;
                best_move = mv;
            }
            alpha = std::max(alpha, best_score);
        }

        return best_move;
    }
};

class FourInARowUI : public bgf::ConsoleUI<char> {
public:
    FourInARowUI() : bgf::ConsoleUI<char>(3) {}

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
        auto make_p = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);
            switch (type) {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                case bgf::PlayerType::AI:
                    return std::make_shared<FourInARowMinimaxPlayer>(name, sym, 5);
                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            }
        };

        return {
            make_p("Player 1 [X]", 'X'),
            make_p("Player 2 [O]", 'O')
        };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int col = 0;
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
                  << "), choose column (0 to 6): ";

        while (!(std::cin >> col) || col < 0 || col > 6) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid column. Enter a number between 0 and 6: ";
        }

        return bgf::Move<char>(0, col, player.get_symbol());
    }
};