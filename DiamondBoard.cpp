#include "DiamondBoard.h"

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, ' ') {}

// A cell is part of the diamond if its Manhattan distance from the center (2,2) is <= 2
bool DiamondBoard::is_valid_diamond(int r, int c) const {
    return std::abs(r - 2) + std::abs(c - 2) <= 2;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!in_bounds(r, c) || !is_valid_diamond(r, c) || board[r][c] != ' ') {
        return false;
    }

    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

//helper to check if there is a continuous line of 'length' in a specific direction (dr, dc)
bool DiamondBoard::has_line(char symbol, int length, int dr, int dc) const {
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (!is_valid_diamond(r, c)) continue;

            //ensure this is the start of the line (the cell before it in this direction is invalid)
            int prev_r = r - dr;
            int prev_c = c - dc;
            if (in_bounds(prev_r, prev_c) && is_valid_diamond(prev_r, prev_c)) {
                continue;
            }

            //check if the next 'length' cells match the symbol
            bool match = true;
            for (int i = 0; i < length; ++i) {
                int curr_r = r + i * dr;
                int curr_c = c + i * dc;
                if (!in_bounds(curr_r, curr_c) || !is_valid_diamond(curr_r, curr_c) || board[curr_r][curr_c] != symbol) {
                    match = false;
                    break;
                }
            }
            if (match) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    // Check for lines of 3 and 4 in all 4 directions
    bool h3 = has_line(sym, 3, 0, 1);  bool h4 = has_line(sym, 4, 0, 1);
    bool v3 = has_line(sym, 3, 1, 0);  bool v4 = has_line(sym, 4, 1, 0);
    bool d3 = has_line(sym, 3, 1, 1);  bool d4 = has_line(sym, 4, 1, 1);
    bool ad3 = has_line(sym, 3, 1, -1); bool ad4 = has_line(sym, 4, 1, -1);

    // Win condition: Line of 3 and Line of 4 in DIFFERENT directions
    if (h3 && (v4 || d4 || ad4)) return true;
    if (v3 && (h4 || d4 || ad4)) return true;
    if (d3 && (h4 || v4 || ad4)) return true;
    if (ad3 && (h4 || v4 || d4)) return true;

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 13 && !is_win(player); // 13 total cells in a diamond
}

//smart AI support

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (is_valid_diamond(r, c) && board[r][c] == ' ') {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    board[move.get_x()][move.get_y()] = ' ';
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}