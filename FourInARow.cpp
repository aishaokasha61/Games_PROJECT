#include "FourInARow_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(ROW_COUNT, COLUMN_COUNT, BLANK) {
}

int FourInARowBoard::find_lowest_empty_row(int column) const {
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            return row;
        }
    }
    return -1;
}

bool FourInARowBoard::has_four_in_direction(int start_row, int start_column, int row_step, int column_step, char symbol) const {
    for (int step = 0; step < WINNING_LENGTH; ++step) {
        int row = start_row + step * row_step;
        int column = start_column + step * column_step;

        if (!in_bounds(row, column) || board[row][column] != symbol) {
            return false;
        }
    }
    return true;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();

    if (column < 0 || column >= columns) {
        return false;
    }

    int row = find_lowest_empty_row(column);
    if (row == -1) {
        return false;
    }

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int column = move.get_y();

    if (column < 0 || column >= columns) {
        return false;
    }

    int topmost_filled_row = find_lowest_empty_row(column) + 1;
    if (topmost_filled_row >= rows) {
        return false;
    }

    board[topmost_filled_row][column] = BLANK;
    --n_moves;
    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();
    const int row_steps[4] = { 0, 1, 1, 1 };
    const int column_steps[4] = { 1, 0, 1, -1 };

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            for (int direction = 0; direction < 4; ++direction) {
                if (has_four_in_direction(row, column, row_steps[direction], column_steps[direction], symbol)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;

    for (int column = 0; column < columns; ++column) {
        int row = find_lowest_empty_row(column);
        if (row != -1) {
            valid_moves.emplace_back(row, column, symbol);
        }
    }
    return valid_moves;
}

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

std::vector<bgf::Move<char>> FourInARowMinimaxPlayer::get_moves_center_first(const bgf::Board<char>& board, char move_symbol) const {
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(move_symbol);
    int center_column = board.get_columns() / 2;

    std::sort(moves.begin(), moves.end(), [center_column](const bgf::Move<char>& first_move, const bgf::Move<char>& second_move) {
        return std::abs(first_move.get_y() - center_column) < std::abs(second_move.get_y() - center_column);
        });
    return moves;
}

int FourInARowMinimaxPlayer::evaluate_board(const bgf::Board<char>& board) const {
    const int row_steps[4] = { 0, 1, 1, 1 };
    const int column_steps[4] = { 1, 0, 1, -1 };
    const int window_values[5] = { 0, 1, 10, 100, 0 };
    char opponent = opponent_symbol();
    int total_score = 0;

    for (int row = 0; row < board.get_rows(); ++row) {
        for (int column = 0; column < board.get_columns(); ++column) {
            for (int direction = 0; direction < 4; ++direction) {
                int own_count = 0;
                int opponent_count = 0;
                bool window_is_inside_board = true;

                for (int step = 0; step < 4; ++step) {
                    int window_row = row + step * row_steps[direction];
                    int window_column = column + step * column_steps[direction];

                    if (!board.in_bounds(window_row, window_column)) {
                        window_is_inside_board = false;
                        break;
                    }

                    char cell = board.get_cell(window_row, window_column);
                    if (cell == symbol) {
                        ++own_count;
                    }
                    else if (cell == opponent) {
                        ++opponent_count;
                    }
                }

                if (!window_is_inside_board) {
                    continue;
                }
                if (opponent_count == 0) {
                    total_score += window_values[own_count];
                }
                if (own_count == 0) {
                    total_score -= window_values[opponent_count];
                }
            }
        }
    }
    return total_score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& simulated_board, int remaining_depth, int alpha, int beta, bool is_my_turn) const {
    bgf::Player<char> own_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (simulated_board.is_win(own_probe)) {
        return WIN_SCORE + remaining_depth;
    }
    if (simulated_board.is_win(opponent_probe)) {
        return -(WIN_SCORE + remaining_depth);
    }
    if (simulated_board.is_draw(own_probe)) {
        return 0;
    }
    if (remaining_depth == 0) {
        return evaluate_board(simulated_board);
    }

    char current_symbol = is_my_turn ? symbol : opponent_symbol();
    int best_score = is_my_turn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : get_moves_center_first(simulated_board, current_symbol)) {
        simulated_board.update_board(move);
        int score = minimax(simulated_board, remaining_depth - 1, alpha, beta, !is_my_turn);
        simulated_board.undo_move(move);

        if (is_my_turn) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
        }
        else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
        }

        if (alpha >= beta) {
            break;
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> simulated_board = real_board->clone();
    if (!simulated_board) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : get_moves_center_first(*simulated_board, symbol)) {
        simulated_board->update_board(move);
        int score = minimax(*simulated_board, SEARCH_DEPTH - 1, best_score, std::numeric_limits<int>::max(), false);
        simulated_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> FourInARowConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter a column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    return bgf::Move<char>(0, column, player.get_symbol());
}
