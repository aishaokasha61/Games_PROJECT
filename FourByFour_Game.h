#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 50;

    bool has_line(char s) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 5;
    static constexpr int WIN_SCORE = 1000;
    static constexpr int INF = 1000000;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int search(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing,
        const bgf::Player<char>& me, const bgf::Player<char>& opp) const;

public:
    FourByFourMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_four_by_four();

