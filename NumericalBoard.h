#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int EMPTY_CELL = 0;
    static constexpr int TARGET_SUM = 15;

    std::array<bool, 10> used_numbers;
    int last_placed_number;

    bool is_winning_line(int first_row, int first_column, int row_step, int column_step) const;
    bool has_winning_line() const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};
