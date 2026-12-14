#include <iostream>
#include <memory>
#include <array>
#include <limits>
#include "BoardGame_FrameWork.h"

#include "MemoryBoard.h"
#include "MemoryConsoleUI.h"

#include "NumericalBoard.h"
#include "NumericalBoardConsoleUI.h"

#include "MisereBoard.h"
#include "MisereConsoleUI.h"

#include "DiamondBoard.h"
#include "DiamondConsoleUI.h"

void playMemoryTicTacToe();
void playNumericalTicTacToe();
void playMisereTicTacToe();
void playDiamondTicTacToe();

int main() {
    int choice;
    do {
        std::cout << "\n=====================================\n";
        std::cout << "   CS213 Board Game Suite (Part 2)   \n";
        std::cout << "=====================================\n";
        std::cout << "1. Play Memory Tic-Tac-Toe\n";
        std::cout << "2. Play Numerical Tic-Tac-Toe\n";
        std::cout << "3. Play Misere Tic-Tac-Toe\n";
        std::cout << "4. Play Diamond Tic-Tac-Toe\n";
        std::cout << "5. Exit\n";
        std::cout << "-------------------------------------\n";
        std::cout << "Enter your choice (1-5): ";

        while (!(std::cin >> choice) || choice < 1 || choice > 5) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Please enter 1, 2, 3, 4, or 5: ";
        }

        switch (choice) {
            case 1: playMemoryTicTacToe(); break;
            case 2: playNumericalTicTacToe(); break;
            case 3: playMisereTicTacToe(); break;
            case 4: playDiamondTicTacToe(); break;
            case 5: std::cout << "Thanks for playing! Exiting program.\n"; break;
        }
    } while (choice != 5);

    return 0;
}

void playNumericalTicTacToe() {
    std::cout << "\n--- Starting Numerical Tic-Tac-Toe ---\n";

    auto board = std::make_shared<NumericalBoard>();
    auto ui = std::make_shared<NumericalBoardConsoleUI>();

    //Call setup_players() which returns the array
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- Numerical Tic-Tac-Toe Finished ---\n";
}

void playMemoryTicTacToe() {
    std::cout << "\n--- Starting Memory Tic-Tac-Toe ---\n";


    auto board = std::make_shared<MemoryBoard>();
    auto ui = std::make_shared<MemoryConsoleUI>();

    //Call setup_players() for Memory
    auto players = ui->setup_players();

    // 2. Pass to Engine
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- Memory Tic-Tac-Toe Finished ---\n";
}

void playMisereTicTacToe() {
    std::cout << "\n--- Starting Misere Tic-Tac-Toe ---\n";

    // 1. Create Board and UI (using char because it uses 'X' and 'O')
    auto board = std::make_shared<MisereBoard>();
    auto ui = std::make_shared<MisereConsoleUI>();

    // 2. Setup players (The UI will ask if they want Human, Random, or Smart AI)
    auto players = ui->setup_players();

    // 3. Run the engine
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- Misere Tic-Tac-Toe Finished ---\n";
}

void playDiamondTicTacToe() {
    std::cout << "\n--- Starting Diamond Tic-Tac-Toe ---\n";
    auto board = std::make_shared<DiamondBoard>();
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
    std::cout << "\n--- Diamond Tic-Tac-Toe Finished ---\n";
}