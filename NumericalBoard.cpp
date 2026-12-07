#include "NumericalBoard.h"

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, EMPTY_CELL), last_placed_number(0) {
    used_numbers.fill(false);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int row = move.get_x();
    int column = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(row, column)) {
        return false;
    }
    if (board[row][column] != EMPTY_CELL) {
        return false;
    }
    if (number < 1 || number > 9) {
        return false;
    }
    if (used_numbers[number]) {
        return false;
    }

    bool odd_player_turn = (n_moves % 2 == 0);
    bool number_is_odd = (number % 2 == 1);
    if (number_is_odd != odd_player_turn) {
        return false;
    }

    board[row][column] = number;
    used_numbers[number] = true;
    last_placed_number = number;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_winning_line(int first_row, int first_column, int row_step, int column_step) const {
    int sum = 0;

    for (int index = 0; index < 3; ++index) {
        int value = board[first_row + index * row_step][first_column + index * column_step];
        if (value == EMPTY_CELL) {
            return false;
        }
        sum += value;
    }

    return sum == TARGET_SUM;
}

bool NumericalBoard::has_winning_line() const {
    for (int index = 0; index < 3; ++index) {
        if (is_winning_line(index, 0, 0, 1) || is_winning_line(0, index, 1, 0)) {
            return true;
        }
    }

    return is_winning_line(0, 0, 1, 1) || is_winning_line(0, 2, 1, -1);
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    if (last_placed_number == 0) {
        return false;
    }

    bool player_uses_odd_numbers = (player.get_symbol() % 2 == 1);
    bool last_number_is_odd = (last_placed_number % 2 == 1);
    if (player_uses_odd_numbers != last_number_is_odd) {
        return false;
    }

    return has_winning_line();
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> valid_moves;
    int first_number = (symbol % 2 == 1) ? 1 : 2;

    for (int number = first_number; number <= 9; number += 2) {
        if (used_numbers[number]) {
            continue;
        }
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < columns; ++column) {
                if (board[row][column] == EMPTY_CELL) {
                    valid_moves.emplace_back(row, column, number);
                }
            }
        }
    }
    return valid_moves;
}
