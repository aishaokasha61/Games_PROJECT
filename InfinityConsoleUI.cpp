#include "InfinityConsoleUI.h"
#include <iostream>
#include <limits>

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(CELL_WIDTH) {
}

std::shared_ptr<bgf::Player<char>> InfinityConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    if (type == bgf::PlayerType::AI) {
        std::cout << "Smart AI is not available in Infinity, using Random Computer instead.\n";
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    std::cout << "\n=== Infinity Tic-Tac-Toe ===\n"
              << "After 6 moves, the oldest mark disappears after every turn.\n\n";

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;
    const int last_index = BOARD_SIZE - 1;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to " << last_index << "): ";

    while (!(std::cin >> row >> column) || row < 0 || row > last_index || column < 0 || column > last_index) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and " << last_index << ": ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
