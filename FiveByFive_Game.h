#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int TOTAL_MOVES = 24;

    bool window_fits_on_board(int row, int column, int row_step, int column_step) const;
    bool window_has_marks(char symbol, int mark_count, int row, int column, int row_step, int column_step) const;

public:
    static constexpr int BOARD_SIZE = 5;
    static constexpr int LINE_LENGTH = 3;

    FiveByFiveBoard();

    static char opponent_of(char symbol);

    bool is_finished() const;
    int count_windows(char symbol, int mark_count) const;
    int count_three_in_a_row(char symbol) const;
    int get_line_lead(char symbol) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FiveByFiveMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int LOOK_AHEAD_MOVES = 3;
    static constexpr int COMPLETE_LINE_SCORE = 100;
    static constexpr int TWO_MARKS_SCORE = 10;
    static constexpr int ONE_MARK_SCORE = 1;

    int score_for(const FiveByFiveBoard& board, char player_symbol) const;
    int evaluate_board(const FiveByFiveBoard& board) const;
    int minimax(FiveByFiveBoard& board, int remaining_moves, bool is_maximizing) const;

public:
    FiveByFiveMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
private:
    static constexpr int CELL_WIDTH = 3;

    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_five_by_five();
