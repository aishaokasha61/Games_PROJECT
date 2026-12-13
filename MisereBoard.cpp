#include "MisereBoard.h"

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, ' '){}

bool MisereBoard::has_line_of_three(char symbol) const { // check all 8 possible line combinaions

    for (int i = 0; i < 3; i++) {
        //checks rows and col
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) return true;
        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol) return true;
    }
    // checks diagonals
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) return true;
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) return true;

    return false;
}

bool MisereBoard::is_win(const bgf::Player<char> &player) const {
    // i only win if the opponent makes a line of 3 (handled in is_lose)
    return false;
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != ' ') return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MisereBoard::is_lose(const bgf::Player<char> &player) const {
    // If the current player just completed a line of 3, they LOSE.
    return has_line_of_three(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char> &player) const {
    // Draw if board is full (9 moves) and no one has lost.
    return n_moves == 9 && !is_lose(player);
}

// Smart AI
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    board[move.get_x()][move.get_y()] = ' ';
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}