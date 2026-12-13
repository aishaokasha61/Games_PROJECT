#pragma once
#include "BoardGame_FrameWork.h"
#include <vector>
#include <memory>

class MisereBoard : public bgf::Board<char> {
private:
    bool has_line_of_three(char symbol) const; // checks if the specific player has a line of 3

public:
    MisereBoard();
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;

    bool update_board(const bgf::Move<char>& move) override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};