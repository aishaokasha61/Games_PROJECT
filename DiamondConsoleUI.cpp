#include "DiamondConsoleUI.h"
#include "DiamondSmartAI.h"
#include <iostream>
#include <limits>
#include <cmath>

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::shared_ptr<bgf::Player<char>> DiamondConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    } else if (type == bgf::PlayerType::AI) {
        return std::make_shared<DiamondSmartAI>(name, symbol);
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::cout << "\n=== Diamond Tic-Tac-Toe ===\n";
    std::cout << "Board is a 5x5 Diamond shape.\n";
    std::cout << "Win by completing a line of 3 AND a line of 4 in different directions!\n";
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-4): ";

    while (true) {
        if (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
            continue;
        }

        // Check if it's actually a diamond cell
        if (std::abs(x - 2) + std::abs(y - 2) > 2) {
            std::cout << ">> That cell is outside the diamond shape! Try again: ";
            continue;
        }

        // Check if cell is empty (using framework's get_cell via board pointer)
        if (player.get_board_ptr() && player.get_board_ptr()->get_cell(x, y) != ' ') {
            std::cout << ">> Cell is occupied! Try again: ";
            continue;
        }

        break;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}