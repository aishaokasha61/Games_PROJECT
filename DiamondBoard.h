#pragma once
#include "BoardGame_FrameWork.h"
#include <vector>
#include <memory>
#include <cmath>

class DiamondBoard : public bgf::Board<char> {
private:
    bool is_valid_diamond(int r, int c) const;
    bool has_line(char symbol, int length, int dr, int dc) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    //for smart AI support
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};