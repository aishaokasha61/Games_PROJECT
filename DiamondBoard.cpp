#include "DiamondBoard.h"

DiamondBoard::DiamondBoard() : bgf::Board<char>(7, 7, ' ') {}

bool DiamondBoard::is_valid_diamond(int r, int c) const {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!in_bounds(r, c) || !is_valid_diamond(r, c) || board[r][c] != ' ')
        return false;                 // engine will re-prompt the player
    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

// True if there is a continuous run of `length` of `symbol` starting in direction (dr,dc)
bool DiamondBoard::has_line(char s, int length, int dr, int dc) const {
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (!is_valid_diamond(r, c)) continue;
            int pr = r - dr, pc = c - dc;                 // must be the START of the run
            if (in_bounds(pr, pc) && is_valid_diamond(pr, pc)) continue;
            bool match = true;
            for (int i = 0; i < length; ++i) {
                int cr = r + i * dr, cc = c + i * dc;
                if (!in_bounds(cr, cc) || !is_valid_diamond(cr, cc) || board[cr][cc] != s) {
                    match = false; break;
                }
            }
            if (match) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& p) const {
    char s = p.get_symbol();
    bool h3 = has_line(s, 3, 0, 1),  h4 = has_line(s, 4, 0, 1);
    bool v3 = has_line(s, 3, 1, 0),  v4 = has_line(s, 4, 1, 0);
    bool d3 = has_line(s, 3, 1, 1),  d4 = has_line(s, 4, 1, 1);
    bool a3 = has_line(s, 3, 1, -1), a4 = has_line(s, 4, 1, -1);
    // Win = a line of 3 AND a line of 4 in DIFFERENT directions
    return (h3 && (v4 || d4 || a4)) ||
           (v3 && (h4 || d4 || a4)) ||
           (d3 && (h4 || v4 || a4)) ||
           (a3 && (h4 || v4 || d4));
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

// --- THE MAGIC FUNCTION FOR THE CORNERS ---
std::vector<std::vector<char>> DiamondBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board; // Copy the real board
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (!is_valid_diamond(r, c)) {
                display[r][c] = '@'; // Put '·' in the corners
            }
        }
    }
    return display;
}