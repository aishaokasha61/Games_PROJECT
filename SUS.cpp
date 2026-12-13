#include "SUS_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK), s_player_score(0), u_player_score(0) {
}

bool SUSBoard::is_sus_line(int first_row, int first_column, int row_step, int column_step) const {
    char first_cell = board[first_row][first_column];
    char middle_cell = board[first_row + row_step][first_column + column_step];
    char last_cell = board[first_row + 2 * row_step][first_column + 2 * column_step];

    return first_cell == 'S' && middle_cell == 'U' && last_cell == 'S';
}

int SUSBoard::count_sus_lines() const {
    int sus_lines = 0;

    for (int index = 0; index < 3; ++index) {
        if (is_sus_line(index, 0, 0, 1)) {
            ++sus_lines;
        }
        if (is_sus_line(0, index, 1, 0)) {
            ++sus_lines;
        }
    }

    if (is_sus_line(0, 0, 1, 1)) {
        ++sus_lines;
    }
    if (is_sus_line(0, 2, 1, -1)) {
        ++sus_lines;
    }
    return sus_lines;
}

int SUSBoard::get_score(char letter) const {
    return (letter == 'S') ? s_player_score : u_player_score;
}

bool SUSBoard::is_full() const {
    return n_moves == rows * columns;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK) {
        return false;
    }
    if (letter != 'S' && letter != 'U') {
        return false;
    }

    int sus_lines_before_move = count_sus_lines();
    board[row][column] = letter;
    ++n_moves;
    int new_sus_lines = count_sus_lines() - sus_lines_before_move;

    if (letter == 'S') {
        s_player_score += new_sus_lines;
    }
    else {
        u_player_score += new_sus_lines;
    }
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] == BLANK) {
        return false;
    }

    char letter = board[row][column];
    int sus_lines_before_removal = count_sus_lines();
    board[row][column] = BLANK;
    --n_moves;
    int lost_sus_lines = sus_lines_before_removal - count_sus_lines();

    if (letter == 'S') {
        s_player_score -= lost_sus_lines;
    }
    else {
        u_player_score -= lost_sus_lines;
    }
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (!is_full()) {
        return false;
    }

    char own_letter = player.get_symbol();
    char opponent_letter = (own_letter == 'S') ? 'U' : 'S';
    return get_score(own_letter) > get_score(opponent_letter);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (!is_full()) {
        return false;
    }

    char own_letter = player.get_symbol();
    char opponent_letter = (own_letter == 'S') ? 'U' : 'S';
    return get_score(own_letter) < get_score(opponent_letter);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return is_full() && s_player_score == u_player_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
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

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(SUSBoard& simulated_board, bool is_my_turn) const {
    bool board_is_full = simulated_board.get_n_moves() == simulated_board.get_rows() * simulated_board.get_columns();
    if (board_is_full) {
        return simulated_board.get_score(symbol) - simulated_board.get_score(opponent_symbol());
    }

    char current_symbol = is_my_turn ? symbol : opponent_symbol();
    int best_score = is_my_turn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : simulated_board.get_valid_moves(current_symbol)) {
        simulated_board.update_board(move);
        int score = minimax(simulated_board, !is_my_turn);
        simulated_board.undo_move(move);

        if (is_my_turn) {
            best_score = std::max(best_score, score);
        }
        else {
            best_score = std::min(best_score, score);
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> cloned_board = real_board->clone();
    SUSBoard* simulated_board = dynamic_cast<SUSBoard*>(cloned_board.get());
    if (!simulated_board) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : simulated_board->get_valid_moves(symbol)) {
        simulated_board->update_board(move);
        int score = minimax(*simulated_board, false);
        simulated_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

char SUSConsoleUI::prompt_first_player_letter() {
    char letter;
    std::cout << "Player 1, choose your letter (S or U): ";

    while (!(std::cin >> letter) || (std::toupper(letter) != 'S' && std::toupper(letter) != 'U')) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter S or U: ";
    }

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return static_cast<char>(std::toupper(letter));
}

std::shared_ptr<bgf::Player<char>> SUSConsoleUI::create_player(const std::string& name, char symbol, bgf::PlayerType type) {
    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<SUSMinimaxPlayer>(name, symbol);
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    std::string first_name = prompt_player_name("Player 1");
    bgf::PlayerType first_type = prompt_player_type("Player 1");
    char first_letter = prompt_first_player_letter();
    char second_letter = (first_letter == 'S') ? 'U' : 'S';
    display_message(std::string("Player 2 will use ") + second_letter + ".");

    std::string second_name = prompt_player_name("Player 2");
    bgf::PlayerType second_type = prompt_player_type("Player 2");

    return {
        create_player(first_name, first_letter, first_type),
        create_player(second_name, second_letter, second_type)
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> column) || row < 0 || row > 2 || column < 0 || column > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
