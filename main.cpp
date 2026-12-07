#include <iostream>
#include <memory>
#include <array>
#include <limits>
#include "BoardGame_FrameWork.h"

// Include your team's Memory Game files
// NOTE: Make sure these filenames match exactly what your teammates named them!
#include "MemoryBoard.h"
#include "MemoryConsoleUI.h"

// Include your Numerical Game files
#include "NumericalBoard.h"
#include "NumericalBoardConsoleUI.h"

// Function prototypes
void playMemoryTicTacToe();
void playNumericalTicTacToe();

int main() {
    int choice;
    do {
        std::cout << "\n=====================================\n";
        std::cout << "   CS213 Board Game Suite (Part 1)   \n";
        std::cout << "=====================================\n";
        std::cout << "1. Play Memory Tic-Tac-Toe\n";
        std::cout << "2. Play Numerical Tic-Tac-Toe\n";
        std::cout << "3. Exit\n";
        std::cout << "-------------------------------------\n";
        std::cout << "Enter your choice (1-3): ";

        while (!(std::cin >> choice) || choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Please enter 1, 2, or 3: ";
        }

        switch (choice) {
            case 1: playMemoryTicTacToe(); break;
            case 2: playNumericalTicTacToe(); break;
            case 3: std::cout << "Thanks for playing! Exiting program.\n"; break;
        }
    } while (choice != 3);

    return 0;
}

void playNumericalTicTacToe() {
    std::cout << "\n--- Starting Numerical Tic-Tac-Toe ---\n";

    auto board = std::make_shared<NumericalBoard>();
    auto ui = std::make_shared<NumericalBoardConsoleUI>();

    // 1. Call setup_players() which returns the array
    auto players = ui->setup_players();

    // 2. Pass to Engine in the EXACT order: (Board, Players, UI)
    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- Numerical Tic-Tac-Toe Finished ---\n";
}

void playMemoryTicTacToe() {
    std::cout << "\n--- Starting Memory Tic-Tac-Toe ---\n";

    // NOTE: Memory usually uses 'char' for symbols ('X' and 'O').
    // If your team used 'int' or 'string', change <char> to match their Board class.
    auto board = std::make_shared<MemoryBoard>();
    auto ui = std::make_shared<MemoryConsoleUI>();

    // 1. Call setup_players() for Memory
    auto players = ui->setup_players();

    // 2. Pass to Engine
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- Memory Tic-Tac-Toe Finished ---\n";
}