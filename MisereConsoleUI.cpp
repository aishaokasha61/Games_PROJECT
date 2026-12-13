#include "MisereConsoleUI.h"
#include "MisereSmartAI.h"
#include <iostream>
#include <limits>

MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::shared_ptr<bgf::Player<char>> MisereConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    else if (type == bgf::PlayerType::AI) {
        // Return the Smart AI!
        return std::make_shared<MisereSmartAI>(name, symbol);
    }

    // Fallback to Random
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    std::cout << "\n=== Misère Tic-Tac-Toe ===\n";
    std::cout << "Goal: AVOID getting three in a row!\n";
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}