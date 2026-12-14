#include "DiamondXO_Game.h"
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : Board<char>(7, 7, blank) {
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (!is_diamond_cell(r, c)) {
                board[r][c] = blocked;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int r, int c) const {
    if (r < 0 || r >= 7 || c < 0 || c >= 7) {
        return false;
    }

    int dr;
    if (r >= 3) {
        dr = r - 3;
    } else {
        dr = 3 - r;
    }

    int dc;
    if (c >= 3) {
        dc = c - 3;
    } else {
        dc = 3 - c;
    }

    if (dr + dc <= 3) {
        return true;
    } else {
        return false;
    }
}

bool DiamondBoard::has_line_of_len(char sym, int len, int required_dir) const {
    int dr_list[4] = { 0, 1, 1, 1 };
    int dc_list[4] = { 1, 0, 1, -1 };

    int dr = dr_list[required_dir];
    int dc = dc_list[required_dir];

    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            int end_r = r + (len - 1) * dr;
            int end_c = c + (len - 1) * dc;

            if (is_diamond_cell(r, c) && is_diamond_cell(end_r, end_c)) {
                bool ok = true;
                for (int k = 0; k < len; k++) {
                    int nr = r + k * dr;
                    int nc = c + k * dc;
                    if (!is_diamond_cell(nr, nc) || board[nr][nc] != sym) {
                        ok = false;
                        break;
                    }
                }

                if (ok) {
                    return true;
                }
            }
        }
    }

    return false;
}

bool DiamondBoard::check_win_condition(char sym) const {
    for (int dir3 = 0; dir3 < 4; dir3++) {
        if (has_line_of_len(sym, 3, dir3)) {
            for (int dir4 = 0; dir4 < 4; dir4++) {
                if (dir3 != dir4 && has_line_of_len(sym, 4, dir4)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool DiamondBoard::update_board(const Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();
    char sym = m.get_symbol();

    if (!is_diamond_cell(r, c)) {
        return false;
    }
    if (board[r][c] != blank) {
        return false;
    }

    board[r][c] = sym;
    n_moves++;
    return true;
}

bool DiamondBoard::undo_move(const Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();

    if (!is_diamond_cell(r, c)) {
        return false;
    }
    if (board[r][c] == blank) {
        return false;
    }

    board[r][c] = blank;
    n_moves--;
    return true;
}

bool DiamondBoard::is_win(const Player<char>& p) const {
    return check_win_condition(p.get_symbol());
}

bool DiamondBoard::is_draw(const Player<char>& p) const {
    char my_sym = p.get_symbol();
    char opp_sym;
    if (my_sym == 'X') {
        opp_sym = 'O';
    } else {
        opp_sym = 'X';
    }

    if (n_moves >= 25 && !check_win_condition(my_sym) && !check_win_condition(opp_sym)) {
        return true;
    }
    return false;
}

unique_ptr<Board<char>> DiamondBoard::clone() const {
    return make_unique<DiamondBoard>(*this);
}

vector<Move<char>> DiamondBoard::get_valid_moves(char sym) const {
    vector<Move<char>> valid;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (is_diamond_cell(r, c) && board[r][c] == blank) {
                valid.push_back(Move<char>(r, c, sym));
            }
        }
    }
    return valid;
}

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(string name, char sym)
    : Player<char>(name, sym, PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    } else {
        return 'X';
    }
}

int DiamondAIPlayer::minimax(Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    Player<char> me(name, symbol, PlayerType::AI);
    Player<char> opp("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(me)) {
        return 100 - depth;
    }
    if (sim_board.is_win(opp)) {
        return depth - 100;
    }
    if (sim_board.is_draw(me) || depth >= 4) {
        return 0;
    }

    if (is_maximizing) {
        int best = -1000;
        vector<Move<char>> moves = sim_board.get_valid_moves(symbol);
        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(moves[i]);
            if (score > best) {
                best = score;
            }
            if (best > alpha) {
                alpha = best;
            }
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    } else {
        int best = 1000;
        vector<Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());
        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(moves[i]);
            if (score < best) {
                best = score;
            }
            if (best < beta) {
                beta = best;
            }
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
}

optional<Move<char>> DiamondAIPlayer::choose_move() {
    const Board<char>* b = get_board_ptr();
    if (!b) {
        return nullopt;
    }

    unique_ptr<Board<char>> sim_board = b->clone();
    if (!sim_board) {
        return nullopt;
    }

    vector<Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) {
        return nullopt;
    }

    int best_score = -1000;
    Move<char> best_move = moves[0];

    for (int i = 0; i < (int)moves.size(); i++) {
        sim_board->update_board(moves[i]);
        int score = minimax(*sim_board, 0, -1000, 1000, false);
        sim_board->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_move = moves[i];
        }
    }

    return best_move;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : ConsoleUI<char>(7) {
}

array<shared_ptr<Player<char>>, 2> DiamondConsoleUI::setup_players() {
    string name1 = prompt_player_name("Player X");
    PlayerType type1 = prompt_player_type("Player X");

    string name2 = prompt_player_name("Player O");
    PlayerType type2 = prompt_player_type("Player O");

    shared_ptr<Player<char>> p1;
    shared_ptr<Player<char>> p2;

    if (type1 == PlayerType::RANDOM) {
        p1 = make_shared<RandomPlayer<char>>(name1, 'X');
    } else if (type1 == PlayerType::AI) {
        p1 = make_shared<DiamondAIPlayer>(name1, 'X');
    } else {
        p1 = make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);
    }

    if (type2 == PlayerType::RANDOM) {
        p2 = make_shared<RandomPlayer<char>>(name2, 'O');
    } else if (type2 == PlayerType::AI) {
        p2 = make_shared<DiamondAIPlayer>(name2, 'O');
    } else {
        p2 = make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);
    }

    return { p1, p2 };
}

optional<Move<char>> DiamondConsoleUI::get_human_move(const Player<char>& p) {
    int x, y;
    cout << "\n" << p.get_name() << " (" << p.get_symbol()
         << "), enter row and col (0 to 6 inside diamond): ";

    while (!(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 6: ";
    }

    return Move<char>(x, y, p.get_symbol());
}
