#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {
    constexpr int DIRECTION_COUNT = 4;
    constexpr int ROW_STEPS[DIRECTION_COUNT] = { 0, 1, 1, 1 };
    constexpr int COLUMN_STEPS[DIRECTION_COUNT] = { 1, 0, 1, -1 };
}

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(BOARD_SIZE, BOARD_SIZE, BLANK) {
}

char FiveByFiveBoard::opponent_of(char symbol) {
    return (symbol == 'X') ? 'O' : 'X';
}

bool FiveByFiveBoard::is_finished() const {
    return n_moves >= TOTAL_MOVES;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (is_finished() || !in_bounds(row, column) || board[row][column] != BLANK) {
        return false;
    }

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] == BLANK) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard::window_fits_on_board(int row, int column, int row_step, int column_step) const {
    int last_row = row + row_step * (LINE_LENGTH - 1);
    int last_column = column + column_step * (LINE_LENGTH - 1);
    return in_bounds(last_row, last_column);
}

bool FiveByFiveBoard::window_has_marks(char symbol, int mark_count, int row, int column, int row_step, int column_step) const {
    int symbol_cells = 0;
    int blank_cells = 0;

    for (int step = 0; step < LINE_LENGTH; ++step) {
        char cell = board[row + row_step * step][column + column_step * step];
        if (cell == symbol) {
            ++symbol_cells;
        }
        else if (cell == BLANK) {
            ++blank_cells;
        }
    }
    return symbol_cells == mark_count && blank_cells == LINE_LENGTH - mark_count;
}

int FiveByFiveBoard::count_windows(char symbol, int mark_count) const {
    int window_count = 0;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            for (int direction = 0; direction < DIRECTION_COUNT; ++direction) {
                int row_step = ROW_STEPS[direction];
                int column_step = COLUMN_STEPS[direction];

                if (window_fits_on_board(row, column, row_step, column_step)
                    && window_has_marks(symbol, mark_count, row, column, row_step, column_step)) {
                    ++window_count;
                }
            }
        }
    }
    return window_count;
}

int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    return count_windows(symbol, LINE_LENGTH);
}

int FiveByFiveBoard::get_line_lead(char symbol) const {
    return count_three_in_a_row(symbol) - count_three_in_a_row(opponent_of(symbol));
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    return is_finished() && get_line_lead(player.get_symbol()) > 0;
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    return is_finished() && get_line_lead(player.get_symbol()) < 0;
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    return is_finished() && get_line_lead(player.get_symbol()) == 0;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    if (is_finished()) {
        return valid_moves;
    }

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                valid_moves.emplace_back(row, column, symbol);
            }
        }
    }
    return valid_moves;
}

FiveByFiveMinimaxPlayer::FiveByFiveMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int FiveByFiveMinimaxPlayer::score_for(const FiveByFiveBoard& board, char player_symbol) const {
    return COMPLETE_LINE_SCORE * board.count_windows(player_symbol, 3)
         + TWO_MARKS_SCORE * board.count_windows(player_symbol, 2)
         + ONE_MARK_SCORE * board.count_windows(player_symbol, 1);
}

int FiveByFiveMinimaxPlayer::evaluate_board(const FiveByFiveBoard& board) const {
    if (board.is_finished()) {
        return board.get_line_lead(symbol) * COMPLETE_LINE_SCORE;
    }
    return score_for(board, symbol) - score_for(board, FiveByFiveBoard::opponent_of(symbol));
}

int FiveByFiveMinimaxPlayer::minimax(FiveByFiveBoard& board, int remaining_moves, bool is_maximizing) const {
    if (remaining_moves == 0 || board.is_finished()) {
        return evaluate_board(board);
    }

    char symbol_to_place = is_maximizing ? symbol : FiveByFiveBoard::opponent_of(symbol);
    int best_score = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : board.get_valid_moves(symbol_to_place)) {
        board.update_board(move);
        int score = minimax(board, remaining_moves - 1, !is_maximizing);
        board.undo_move(move);

        if (is_maximizing) {
            best_score = std::max(best_score, score);
        }
        else {
            best_score = std::min(best_score, score);
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> FiveByFiveMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> cloned_board = current_board->clone();
    FiveByFiveBoard* simulation_board = dynamic_cast<FiveByFiveBoard*>(cloned_board.get());
    if (!simulation_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidate_moves = simulation_board->get_valid_moves(symbol);
    if (candidate_moves.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidate_moves) {
        simulation_board->update_board(move);
        int score = minimax(*simulation_board, LOOK_AHEAD_MOVES - 1, false);
        simulation_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(CELL_WIDTH) {
}

std::shared_ptr<bgf::Player<char>> FiveByFiveConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    switch (type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<FiveByFiveMinimaxPlayer>(name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::cout << "\n=== 5x5 Tic-Tac-Toe ===\n"
              << "The game ends after 24 moves. The player with more lines of three wins.\n\n";

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;
    const int last_index = FiveByFiveBoard::BOARD_SIZE - 1;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to " << last_index << "): ";

    while (!(std::cin >> row >> column) || row < 0 || row > last_index || column < 0 || column > last_index) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and " << last_index << ": ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}

void play_five_by_five() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    for (const auto& player : players) {
        std::cout << player->get_name() << " (" << player->get_symbol() << ") lines of three: "
                  << board->count_three_in_a_row(player->get_symbol()) << "\n";
    }
}
