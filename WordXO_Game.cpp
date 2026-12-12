
#include "WordXO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== WordXOBoard ====================

WordXOBoard::WordXOBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    words.reserve(972);
    std::ifstream wordlist("dic.txt");
    std::string word;
    while ( wordlist >> word ) {
        words.insert(word);
    }
}

bool WordXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || sym < 'A' || sym > 'Z') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordXOBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (forms_valid_word(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        if (forms_valid_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }
    return forms_valid_word(board[0][0], board[1][1], board[2][2]) || forms_valid_word(board[0][2], board[1][1], board[2][0]);
}

bool WordXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

bool WordXOBoard::forms_valid_word(char a, char b, char c) const
{
    if(a == BLANK || b == BLANK || c == BLANK) return false;
    std::string word {a, b, c};
    return words.find(word) != words.end();
}

std::unique_ptr<bgf::Board<char>> WordXOBoard::clone() const {
    return std::make_unique<WordXOBoard>(*this);
}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(const char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for(int k = 0; k < 26; ++k) {
                    moves.emplace_back(i, j, static_cast<char> ('A' + k));
                }
            }
        }
    }
    return moves;
}

// ==================== WordXOMinimaxPlayer ====================

int WordXOMinimaxPlayer::minimax(bgf::Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const
{
   bgf::Player<char> dummy_player ("sim", this->symbol, bgf::PlayerType::AI);
   if(sim_board.is_win(dummy_player)) return is_maximizing ? (-INF - depth) : (INF + depth);
   if (sim_board.is_draw(dummy_player)) return 0;
   if (depth == 0) return evaluate_board(sim_board, !is_maximizing);
   std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(this->symbol);
   if (moves.empty()) return evaluate_board(sim_board, !is_maximizing);
   if (is_maximizing) {
       int max_eval = -INF;
       for (const auto& move : moves) {
           if(!sim_board.update_board(move)) continue;
           int eval = minimax(sim_board, depth - 1, false, alpha, beta);
           sim_board.undo_move(move);
           max_eval = std::max(max_eval, eval);
           alpha = std::max(alpha, eval);
           if (beta <= alpha) break; // Beta cut-off
       }
       return max_eval;
   } else {
       int min_eval = INF;
       for (const auto& move : moves) {
           if(!sim_board.update_board(move)) continue;
           int eval = minimax(sim_board, depth - 1, true, alpha, beta);
           sim_board.undo_move(move);
           min_eval = std::min(min_eval, eval);
           beta = std::min(beta, eval);
           if (beta <= alpha) break; // Alpha cut-off
       }
       return min_eval;
   }
}

int WordXOMinimaxPlayer::evaluate_board(const bgf::Board<char> &sim_board, bool last_mover_was_max) const
{
    if(sim_board.is_win(*this)) return last_mover_was_max ? INF : -INF;
    bgf::Player<char> dummy_opp ("opp", (this->symbol), bgf::PlayerType::HUMAN);
    if(sim_board.is_draw(dummy_opp)) return 0;
    int score = 0;
    const auto& mat = sim_board.get_board_matrix();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if(mat[i][j] != ' ') score += (i==1 && j==1) ? 3 : 1;
        }
    }
    return last_mover_was_max ? score : -score;
}

WordXOMinimaxPlayer::WordXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

std::optional<bgf::Move<char>> WordXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = -INF;
    int alpha = -INF;
    int beta = INF;
    std::vector<bgf::Move<char>> best_moves;
    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        if (sim_board->is_win(*this)) {
            sim_board->undo_move(move);
            return move;
        }
        int score = minimax(*sim_board, MAX_DEPTH - 1, false, alpha, beta);
        sim_board->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        } else if (score == best_score) {
            best_moves.push_back(move);
        }
        alpha = std::max(alpha, best_score);
    }
    if (best_moves.empty()) return candidates.front();
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<int> dist(0, best_moves.size() - 1);
    return best_moves[dist(rng)];
}

// ==================== WordXOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name() << " enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    std::cout << "Enter an uppercase letter (A-Z): ";
    while (!(std::cin >> letter) || letter < 'A' || letter > 'Z') {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter an uppercase letter (A-Z): ";
    }
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return bgf::Move<char>(x, y, letter);
}
