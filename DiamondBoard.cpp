#include "DiamondBoard.h"

DiamondBoard::DiamondBoard() : bgf::Board<char>(7, 7, ' ') {}

bool DiamondBoard::is_valid_diamond(int r, int c) const {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!is_valid_diamond(r, c) || board[r][c] != ' ')
        return false;
    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

// FIXED: removed the pr/pc "line start" check that was missing middle lines
bool DiamondBoard::has_line(char s, int length, int dr, int dc) const {
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (!is_valid_diamond(r, c)) continue;
            bool ok = true;
            for (int i = 0; i < length; ++i) {
                int cr = r + i * dr, cc = c + i * dc;
                if (!is_valid_diamond(cr, cc) || board[cr][cc] != s) {
                    ok = false; break;
                }
            }
            if (ok) return true;
        }
    }
    return false;
}

// SIMPLIFIED: loop over directions instead of 8 separate booleans
bool DiamondBoard::is_win(const bgf::Player<char>& p) const {
    constexpr int dirs[4][2] = {{0,1}, {1,0}, {1,1}, {1,-1}};
    const char s = p.get_symbol();
    for (int i = 0; i < 4; ++i) {
        if (!has_line(s, 3, dirs[i][0], dirs[i][1])) continue;
        for (int j = 0; j < 4; ++j) {
            if (i != j && has_line(s, 4, dirs[j][0], dirs[j][1])) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& p) const {
    return n_moves == 25 && !is_win(p);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char s) const {
    std::vector<bgf::Move<char>> m;
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 7; ++c)
            if (is_valid_diamond(r, c) && board[r][c] == ' ')
                m.emplace_back(r, c, s);
    return m;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& mv) {
    board[mv.get_x()][mv.get_y()] = ' ';
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<std::vector<char>> DiamondBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 7; ++c)
            if (!is_valid_diamond(r, c))
                display[r][c] = '@';
    return display;
}