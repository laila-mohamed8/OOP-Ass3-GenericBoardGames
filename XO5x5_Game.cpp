#include "XO5x5_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== XO5x5Board ====================

XO5x5Board::XO5x5Board()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool XO5x5Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool XO5x5Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XO5x5Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves == 24) {
        int mypoints = 0, oppoints = 0;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
                if(i < 3 && board[i + 1][j] == board[i][j] && board[i + 2][j] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(j < 3 && board[i][j + 1] == board[i][j] && board[i][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j < 3 && board[i + 1][j + 1] == board[i][j] && board[i + 2][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j > 1 && board[i + 1][j - 1] == board[i][j] && board[i + 2][j - 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
            }
        }
        return mypoints > oppoints;
    }
    return false;
}

bool XO5x5Board::is_draw(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves == 24) {
        int mypoints = 0, oppoints = 0;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
                if(i < 3 && board[i + 1][j] == board[i][j] && board[i + 2][j] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(j < 3 && board[i][j + 1] == board[i][j] && board[i][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j < 3 && board[i + 1][j + 1] == board[i][j] && board[i + 2][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j > 1 && board[i + 1][j - 1] == board[i][j] && board[i + 2][j - 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
            }
        }
        return mypoints == oppoints;
    }
    return false;
}

bool XO5x5Board::is_lose(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();
    if (n_moves == 24) {
        int mypoints = 0, oppoints = 0;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
                if(i < 3 && board[i + 1][j] == board[i][j] && board[i + 2][j] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(j < 3 && board[i][j + 1] == board[i][j] && board[i][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j < 3 && board[i + 1][j + 1] == board[i][j] && board[i + 2][j + 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
                if(i < 3 && j > 1 && board[i + 1][j - 1] == board[i][j] && board[i + 2][j - 2] == board[i][j]){
                    if (board[i][j] == s) mypoints++;
                    else if (board[i][j] != s && board[i][j] != BLANK) oppoints++;
                }
            }
        }
        return mypoints < oppoints;
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> XO5x5Board::clone() const {
    return std::make_unique<XO5x5Board>(*this);
}

std::vector<bgf::Move<char>> XO5x5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(24 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== XO5x5MinimaxPlayer ====================

XO5x5MinimaxPlayer::XO5x5MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int XO5x5MinimaxPlayer::count_three_in_a_row(const std::vector<std::vector<char>> &board, char s) const
{
    int count = 0;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] != s) continue;
            if (i < 3 && board[i + 1][j] == s && board[i + 2][j] == s) count++;
            if (j < 3 && board[i][j + 1] == s && board[i][j + 2] == s) count++;
            if (i < 3 && j < 3 && board[i + 1][j + 1] == s && board[i + 2][j + 2] == s) count++;
            if (i < 3 && j > 1 && board[i + 1][j - 1] == s && board[i + 2][j - 2] == s) count++;
        }
    }
    return count;
}

int XO5x5MinimaxPlayer::evaluate_board(const bgf::Board<char>& board) const
{
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (board.is_win(self_probe)) return 10000;
    if (board.is_win(opp_probe)) return -10000;
    if (board.is_draw(self_probe)) return 0;
    const auto& board_matrix = board.get_board_matrix();
    int mypoints = count_three_in_a_row(board_matrix, this->symbol);
    int oppoints = count_three_in_a_row(board_matrix, opponent_symbol());
    return (mypoints - oppoints) * 100;
}

char XO5x5MinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO5x5MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = -INF;
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = INF;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(move);
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}
 
std::optional<bgf::Move<char>> XO5x5MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = -INF;
    int alpha = -INF;
    int beta = INF;
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== XO5x5ConsoleUI ====================

XO5x5ConsoleUI::XO5x5ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO5x5ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XO5x5MinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XO5x5ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}