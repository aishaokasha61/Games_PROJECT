#pragma once

#include "BoardGame_FrameWork.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    int s_player_score;
    int u_player_score;

    bool is_sus_line(int first_row, int first_column, int row_step, int column_step) const;
    int count_sus_lines() const;
    bool is_full() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char letter) const;
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(SUSBoard& simulated_board, bool is_my_turn) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    char prompt_first_player_letter();
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& name, char symbol, bgf::PlayerType type);

public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
