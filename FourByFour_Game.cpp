#include "FourByFour_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
    
    const int STEP_DIRS[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
    const int LINE_DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
}

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int tx = move.get_x();
    int ty = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym) return false;                      
    if (board[tx][ty] != BLANK) return false;                  
    if (std::abs(fx - tx) + std::abs(fy - ty) != 1) return false; 

    board[fx][fy] = BLANK;
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int tx = move.get_x();
    int ty = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != BLANK) return false;

    board[tx][ty] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::has_line(char s) const {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (const auto& d : LINE_DIRS) {
                int er = r + 2 * d[0];
                int ec = c + 2 * d[1];
                if (!in_bounds(er, ec)) continue;

                if (board[r][c] == s &&
                    board[r + d[0]][c + d[1]] == s &&
                    board[er][ec] == s) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (has_line('X') || has_line('O')) return false;

    if (n_moves >= MAX_MOVES) return true;
    char other = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(other).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            for (const auto& d : STEP_DIRS) {
                int nx = i + d[0];
                int ny = j + d[1];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}
int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    const auto& m = b.get_board_matrix();
    char me = this->symbol;
    char opp = opponent_symbol();
    int score = 0;

    for (int r = 0; r < b.get_rows(); ++r) {
        for (int c = 0; c < b.get_columns(); ++c) {
            for (const auto& d : LINE_DIRS) {
                int er = r + 2 * d[0];
                int ec = c + 2 * d[1];
                if (!b.in_bounds(er, ec)) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = m[r + k * d[0]][c + k * d[1]];
                    if (cell == me) ++mine;
                    else if (cell == opp) ++theirs;
                }
                if (theirs == 0) score += mine * mine;
                else if (mine == 0) score -= theirs * theirs;
            }
        }
    }
    return score;
}

int FourByFourMinimaxPlayer::search(bgf::Board<char>& b, int depth, int alpha, int beta,
    bool maximizing, const bgf::Player<char>& me, const bgf::Player<char>& opp) const {
    if (b.is_win(me)) return WIN_SCORE - depth;
    if (b.is_win(opp)) return depth - WIN_SCORE;
    if (b.is_draw(me)) return 0;
    if (depth >= MAX_DEPTH) return evaluate(b);

    char sym = maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(sym);
    if (moves.empty()) return 0;

    if (maximizing) {
        int best = -INF;
        for (const auto& mv : moves) {
            b.update_board(mv);
            best = std::max(best, search(b, depth + 1, alpha, beta, false, me, opp));
            b.undo_move(mv);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = INF;
        for (const auto& mv : moves) {
            b.update_board(mv);
            best = std::min(best, search(b, depth + 1, alpha, beta, true, me, opp));
            b.undo_move(mv);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> me(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int best_score = -INF;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = search(*sim_board, 1, best_score, INF, false, me, opp);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x from_y to_x to_y (0 to 3): ";

    auto in_range = [](int v) { return v >= 0 && v <= 3; };

    while (!(std::cin >> fx >> fy >> tx >> ty) ||
        !in_range(fx) || !in_range(fy) || !in_range(tx) || !in_range(ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }
    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}

void play_four_by_four() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
