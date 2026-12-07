#include "MemoryConsoleUI.h"
#include <iostream>
#include <limits>

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(BOARD_SIZE) {
}

std::shared_ptr<bgf::Player<char>> MemoryConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    if (type == bgf::PlayerType::AI) {
        std::cout << "Smart AI is not available in Memory, using Random Computer instead.\n";
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    std::cout << "\n=== Memory Tic-Tac-Toe ===\n"
              << "Marks are hidden as soon as they are placed.\n\n";

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    const int last_index = BOARD_SIZE - 1;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to " << last_index << "): ";

    while (!(std::cin >> x >> y) || x < 0 || x > last_index || y < 0 || y > last_index) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and " << last_index << ": ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
