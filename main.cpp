#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include "BoardGame_FrameWork.h"

#include "XO_Game.h"

#include "MemoryBoard.h"
#include "MemoryConsoleUI.h"
#include "NumericalBoard.h"
#include "NumericalBoardConsoleUI.h"

#include "MisereBoard.h"
#include "MisereConsoleUI.h"
#include "DiamondBoard.h"
#include "DiamondConsoleUI.h"

#include "FourInARow.h"
#include "InfinityBoard.h"
#include "InfinityConsoleUI.h"
#include "SUS.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"

template <typename BoardType, typename UIType, typename SymbolType = char>
void run_game(const std::string& title) {
    std::cout << "\n--- Starting " << title << " ---\n";

    auto board = std::make_shared<BoardType>();
    auto ui    = std::make_shared<UIType>();
    auto players = ui->setup_players();

    bgf::GameEngine<SymbolType> engine(board, players, ui);
    engine.run();

    std::cout << "\n--- " << title << " Finished ---\n";
}


void play_xo()            { run_game<XOBoard,              XOConsoleUI>              ("Classic X-O"); }
void play_memory()        { run_game<MemoryBoard,          MemoryConsoleUI>          ("Memory Tic-Tac-Toe"); }
void play_numerical()     { run_game<NumericalBoard,       NumericalBoardConsoleUI, int>("Numerical Tic-Tac-Toe"); }
void play_misere()        { run_game<MisereBoard,          MisereConsoleUI>          ("Misere Tic-Tac-Toe"); }
void play_diamond()       { run_game<DiamondBoard,         DiamondConsoleUI>         ("Diamond Tic-Tac-Toe"); }
void play_four_in_a_row() { run_game<FourInARowBoard,      FourInARowConsoleUI>      ("Four-in-a-Row"); }
void play_infinity()      { run_game<InfinityBoard,        InfinityConsoleUI>        ("Infinity Tic-Tac-Toe"); }
void play_sus()           { run_game<SUSBoard,             SUSConsoleUI>             ("SUS"); }
void play_four_by_four();
void play_pyramid();
void play_five_by_five();
void play_word();

int main() {
    const int EXIT_CHOICE = 0;
    const int LAST_GAME   = 12;

    int choice;
    do {
        std::cout << "\n=====================================\n";
        std::cout << "      CS213 Board Game Suite\n";
        std::cout << "=====================================\n";
        std::cout << " 1. Classic X-O\n";
        std::cout << " 2. 4x4 Tic-Tac-Toe\n";
        std::cout << " 3. Pyramid Tic-Tac-Toe\n";
        std::cout << " 4. Infinity Tic-Tac-Toe\n";
        std::cout << " 5. Memory Tic-Tac-Toe\n";
        std::cout << " 6. Numerical Tic-Tac-Toe\n";
        std::cout << " 7. Misere Tic-Tac-Toe\n";
        std::cout << " 8. Four-in-a-Row\n";
        std::cout << " 9. 5x5 Tic-Tac-Toe\n";
        std::cout << "10. SUS\n";
        std::cout << "11. Word Tic-Tac-Toe\n";
        std::cout << "12. Diamond Tic-Tac-Toe\n";
        std::cout << " 0. Exit\n";
        std::cout << "-------------------------------------\n";
        std::cout << "Enter your choice (0-" << LAST_GAME << "): ";

        while (!(std::cin >> choice) || choice < EXIT_CHOICE || choice > LAST_GAME) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Please enter 0 to " << LAST_GAME << ": ";
        }

        switch (choice) {
            case 1:  play_xo();            break;
            case 2:  play_four_by_four();  break;
            case 3:  play_pyramid();       break;
            case 4:  play_infinity();      break;
            case 5:  play_memory();        break;
            case 6:  play_numerical();     break;
            case 7:  play_misere();        break;
            case 8:  play_four_in_a_row(); break;
            case 9:  play_five_by_five();  break;
            case 10: play_sus();           break;
            case 11: play_word();          break;
            case 12: play_diamond();       break;
            case EXIT_CHOICE:
                std::cout << "Thanks for playing! Exiting program.\n";
                break;
        }
    } while (choice != EXIT_CHOICE);

    return 0;
}