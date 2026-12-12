
#pragma once
 
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <random>
#include <fstream>

class WordXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::unordered_set <std::string> words;
public:
    WordXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool forms_valid_word(char a, char b, char c) const;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(const char symbol) const override;
};

class WordXOMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;
    static constexpr int INF = 1000000;
    int minimax(bgf::Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const;
    int evaluate_board(const bgf::Board<char> &sim_board, bool last_mover_was_max) const;

public:
    WordXOMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};