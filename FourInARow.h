#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int ROW_COUNT = 6;
    static constexpr int COLUMN_COUNT = 7;
    static constexpr int WINNING_LENGTH = 4;

    int find_lowest_empty_row(int column) const;
    bool has_four_in_direction(int start_row, int start_column, int row_step, int column_step, char symbol) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 6;
    static constexpr int WIN_SCORE = 100000;

    char opponent_symbol() const;
    std::vector<bgf::Move<char>> get_moves_center_first(const bgf::Board<char>& board, char move_symbol) const;
    int evaluate_board(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& simulated_board, int remaining_depth, int alpha, int beta, bool is_my_turn) const;

public:
    FourInARowMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
