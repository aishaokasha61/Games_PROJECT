#include "Infinity_Game.h"

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK) {
        return false;
    }

    if (n_moves >= MOVES_BEFORE_REMOVAL) {
        std::pair<int, int> oldest_position = placed_positions.front();
        placed_positions.pop();
        board[oldest_position.first][oldest_position.second] = BLANK;
    }

    board[row][column] = symbol;
    placed_positions.push({ row, column });
    ++n_moves;
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int index = 0; index < 3; ++index) {
        bool row_wins = board[index][0] == symbol && board[index][1] == symbol && board[index][2] == symbol;
        bool column_wins = board[0][index] == symbol && board[1][index] == symbol && board[2][index] == symbol;
        if (row_wins || column_wins) {
            return true;
        }
    }

    bool main_diagonal_wins = board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol;
    bool anti_diagonal_wins = board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol;
    return main_diagonal_wins || anti_diagonal_wins;
}

bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                valid_moves.emplace_back(row, column, symbol);
            }
        }
    }
    return valid_moves;
}
