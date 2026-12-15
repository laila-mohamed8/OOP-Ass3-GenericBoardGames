#include "MisereXO_Game.h"
#include <iostream>
#include <limits>

MisereBoard::MisereBoard()
    : Board<char>(3, 3, blank) {
}

bool MisereBoard::check_three(char sym) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) {
            return true;
        }
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) {
            return true;
        }
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) {
        return true;
    }
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }

    return false;
}

bool MisereBoard::update_board(const Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();
    char sym = m.get_symbol();

    if (r < 0 || r >= 3 || c < 0 || c >= 3) {
        return false;
    }
    if (board[r][c] != blank) {
        return false;
    }

    board[r][c] = sym;
    n_moves++;
    return true;
}

bool MisereBoard::is_win(const Player<char>& p) const {
    char my_sym = p.get_symbol();
    char opp_sym;
    if (my_sym == 'X') {
        opp_sym = 'O';
    } else {
        opp_sym = 'X';
    }

    return check_three(opp_sym);
}

bool MisereBoard::is_draw(const Player<char>& p) const {
    char my_sym = p.get_symbol();
    char opp_sym;
    if (my_sym == 'X') {
        opp_sym = 'O';
    } else {
        opp_sym = 'X';
    }

    if (n_moves >= 9 && !check_three(my_sym) && !check_three(opp_sym)) {
        return true;
    }

    return false;
}

vector<Move<char>> MisereBoard::get_valid_moves(char sym) const {
    vector<Move<char>> valid;
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (board[r][c] == blank) {
                valid.push_back(Move<char>(r, c, sym));
            }
        }
    }
    return valid;
}

std::unique_ptr<Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

MisereAIPlayer::MisereAIPlayer(string name, char sym)
    : Player<char>(name, sym, PlayerType::AI) {
}

char MisereAIPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    } else {
        return 'X';
    }
}

int MisereAIPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> me(name, symbol, PlayerType::AI);
    Player<char> opp("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(me)) {
        return 10 - depth;
    }
    if (sim_board.is_win(opp)) {
        return depth - 10;
    }
    if (sim_board.is_draw(me)) {
        return 0;
    }

    if (is_maximizing) {
        int best = -1000;
        vector<Move<char>> moves = sim_board.get_valid_moves(symbol);
        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, depth + 1, false);
            sim_board.undo_move(moves[i]);
            if (score > best) {
                best = score;
            }
        }
        return best;
    } else {
        int best = 1000;
        vector<Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());
        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, depth + 1, true);
            sim_board.undo_move(moves[i]);
            if (score < best) {
                best = score;
            }
        }
        return best;
    }
}

optional<Move<char>> MisereAIPlayer::choose_move() {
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
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_move = moves[i];
        }
    }

    return best_move;
}

MisereConsoleUI::MisereConsoleUI()
    : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> MisereConsoleUI::setup_players() {
    string name1 = prompt_player_name("Player X");
    PlayerType type1 = prompt_player_type("Player X");

    string name2 = prompt_player_name("Player O");
    PlayerType type2 = prompt_player_type("Player O");

    shared_ptr<Player<char>> p1;
    shared_ptr<Player<char>> p2;

    if (type1 == PlayerType::RANDOM) {
        p1 = make_shared<RandomPlayer<char>>(name1, 'X');
    } else if (type1 == PlayerType::AI) {
        p1 = make_shared<MisereAIPlayer>(name1, 'X');
    } else {
        p1 = make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);
    }

    if (type2 == PlayerType::RANDOM) {
        p2 = make_shared<RandomPlayer<char>>(name2, 'O');
    } else if (type2 == PlayerType::AI) {
        p2 = make_shared<MisereAIPlayer>(name2, 'O');
    } else {
        p2 = make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);
    }
    return { p1, p2 };
}

optional<Move<char>> MisereConsoleUI::get_human_move(const Player<char>& p) {
    int x, y;
    cout << "\n" << p.get_name() << " (" << p.get_symbol()
         << "), enter row and col (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return Move<char>(x, y, p.get_symbol());
}
