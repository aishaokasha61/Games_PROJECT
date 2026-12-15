#pragma once
#include "BoardGame_FrameWork.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int WORD_LENGTH = 3;

    std::shared_ptr<std::unordered_set<std::string>> valid_words;

    std::string read_line(int line_index) const;

public:
    static constexpr int BOARD_SIZE = 3;

    explicit WordBoard(const std::string& dictionary_file_name);

    bool is_dictionary_loaded() const;
    bool contains_valid_word() const;
    std::vector<bgf::Move<char>> get_winning_moves() const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int LOOK_AHEAD_MOVES = 2;
    static constexpr int WINNING_SCORE = 1;
    static constexpr int NEUTRAL_SCORE = 0;
    static constexpr int LOSING_SCORE = -1;

    std::mt19937 random_generator{ std::random_device{}() };

    bgf::Move<char> pick_random_move(const std::vector<bgf::Move<char>>& moves);
    int minimax(WordBoard& board, int remaining_moves, bool is_my_turn) const;

public:
    WordSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
private:
    static constexpr int CELL_WIDTH = 3;

    bool is_valid_input(int row, int column, char letter) const;
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_word();
