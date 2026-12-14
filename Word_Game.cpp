#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
    struct Cell {
        int row;
        int column;
    };

    constexpr int LINE_COUNT = 8;
    constexpr Cell WORD_LINES[LINE_COUNT][3] = {
        { {0, 0}, {0, 1}, {0, 2} },
        { {1, 0}, {1, 1}, {1, 2} },
        { {2, 0}, {2, 1}, {2, 2} },
        { {0, 0}, {1, 0}, {2, 0} },
        { {0, 1}, {1, 1}, {2, 1} },
        { {0, 2}, {1, 2}, {2, 2} },
        { {0, 0}, {1, 1}, {2, 2} },
        { {0, 2}, {1, 1}, {2, 0} }
    };
}

WordBoard::WordBoard(const std::string& dictionary_file_name)
    : bgf::Board<char>(BOARD_SIZE, BOARD_SIZE, BLANK),
      valid_words(std::make_shared<std::unordered_set<std::string>>()) {
    std::ifstream dictionary_file(dictionary_file_name);
    std::string word;

    while (dictionary_file >> word) {
        if (static_cast<int>(word.size()) != WORD_LENGTH) {
            continue;
        }

        for (char& letter : word) {
            letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        }
        valid_words->insert(word);
    }
}

bool WordBoard::is_dictionary_loaded() const {
    return !valid_words->empty();
}

std::string WordBoard::read_line(int line_index) const {
    std::string text;
    for (int position = 0; position < WORD_LENGTH; ++position) {
        const Cell& cell = WORD_LINES[line_index][position];
        text += board[cell.row][cell.column];
    }
    return text;
}

bool WordBoard::contains_valid_word() const {
    for (int line_index = 0; line_index < LINE_COUNT; ++line_index) {
        if (valid_words->count(read_line(line_index)) > 0) {
            return true;
        }
    }
    return false;
}

std::vector<bgf::Move<char>> WordBoard::get_winning_moves() const {
    std::vector<bgf::Move<char>> winning_moves;

    for (int line_index = 0; line_index < LINE_COUNT; ++line_index) {
        std::string text = read_line(line_index);
        if (std::count(text.begin(), text.end(), BLANK) != 1) {
            continue;
        }

        int blank_position = static_cast<int>(text.find(BLANK));
        const Cell& blank_cell = WORD_LINES[line_index][blank_position];

        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            text[blank_position] = letter;
            if (valid_words->count(text) > 0) {
                winning_moves.emplace_back(blank_cell.row, blank_cell.column, letter);
            }
        }
    }
    return winning_moves;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK) {
        return false;
    }

    if (letter < 'A' || letter > 'Z') {
        return false;
    }

    board[row][column] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] == BLANK) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    return contains_valid_word();
}

bool WordBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns && !contains_valid_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> valid_moves;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != BLANK) {
                continue;
            }

            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                valid_moves.emplace_back(row, column, letter);
            }
        }
    }
    return valid_moves;
}

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

bgf::Move<char> WordSmartPlayer::pick_random_move(const std::vector<bgf::Move<char>>& moves) {
    std::uniform_int_distribution<int> distribution(0, static_cast<int>(moves.size()) - 1);
    return moves[distribution(random_generator)];
}

int WordSmartPlayer::minimax(WordBoard& board, int remaining_moves, bool is_my_turn) const {
    if (!board.get_winning_moves().empty()) {
        return is_my_turn ? WINNING_SCORE : LOSING_SCORE;
    }

    std::vector<bgf::Move<char>> moves = board.get_valid_moves(symbol);
    if (remaining_moves == 0 || moves.empty()) {
        return NEUTRAL_SCORE;
    }

    int best_score = is_my_turn ? LOSING_SCORE : WINNING_SCORE;

    for (const auto& move : moves) {
        board.update_board(move);
        int score = minimax(board, remaining_moves - 1, !is_my_turn);
        board.undo_move(move);

        if (is_my_turn) {
            best_score = std::max(best_score, score);
        }
        else {
            best_score = std::min(best_score, score);
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> cloned_board = current_board->clone();
    WordBoard* simulation_board = dynamic_cast<WordBoard*>(cloned_board.get());
    if (!simulation_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> winning_moves = simulation_board->get_winning_moves();
    if (!winning_moves.empty()) {
        return pick_random_move(winning_moves);
    }

    std::vector<bgf::Move<char>> candidate_moves = simulation_board->get_valid_moves(symbol);
    if (candidate_moves.empty()) {
        return std::nullopt;
    }

    int best_score = LOSING_SCORE;
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidate_moves) {
        simulation_board->update_board(move);
        int score = minimax(*simulation_board, LOOK_AHEAD_MOVES - 1, false);
        simulation_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
        }
        if (score == best_score) {
            best_moves.push_back(move);
        }
    }
    return pick_random_move(best_moves);
}

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(CELL_WIDTH) {
}

bool WordConsoleUI::is_valid_input(int row, int column, char letter) const {
    bool cell_is_inside_board = row >= 0 && row < WordBoard::BOARD_SIZE
                             && column >= 0 && column < WordBoard::BOARD_SIZE;
    bool letter_is_alphabetic = std::isalpha(static_cast<unsigned char>(letter)) != 0;
    return cell_is_inside_board && letter_is_alphabetic;
}

std::shared_ptr<bgf::Player<char>> WordConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    switch (type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<WordSmartPlayer>(name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::cout << "\n=== Word Tic-Tac-Toe ===\n"
              << "Place any letter on an empty cell. The first player to form a valid\n"
              << "3-letter word in a row, column or diagonal wins.\n\n";

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;
    char letter;
    const int last_index = WordBoard::BOARD_SIZE - 1;

    std::cout << "\n" << player.get_name() << ", enter x, y (0 to " << last_index << ") and a letter: ";

    while (!(std::cin >> row >> column >> letter) || !is_valid_input(row, column, letter)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x, y (0 to " << last_index << ") and a letter: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(row, column, letter);
}

void play_word() {
    auto board = std::make_shared<WordBoard>("dic.txt");
    if (!board->is_dictionary_loaded()) {
        std::cout << "Could not load dic.txt. Put it next to the program and try again.\n";
        return;
    }

    auto ui = std::make_shared<WordConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
