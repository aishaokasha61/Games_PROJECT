#pragma once
#include "BoardGame_FrameWork.h"
#include <vector>
#include <memory>
#include <cmath>

class DiamondBoard : public bgf::Board<char> {
public:
    DiamondBoard();
    bool is_valid_diamond(int r, int c) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    // This overrides the framework's default printer to show '@' in the corners
    std::vector<std::vector<char>> get_display_matrix() const override;

private:
    bool has_line(char symbol, int length, int dr, int dc) const;
};