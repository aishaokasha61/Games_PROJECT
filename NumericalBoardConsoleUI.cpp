#include "NumericalBoardConsoleUI.h"

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalBoardConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

    // --- Player 1 (Odd Numbers: 1, 3, 5, 7, 9) -> Symbol 1 ---
    std::string name1 = prompt_player_name("Player 1 (Odd numbers)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    if (type1 == bgf::PlayerType::HUMAN) {
        players[0] = std::make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    } else {
        players[0] = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
    }

    // --- Player 2 (Even Numbers: 2, 4, 6, 8) -> Symbol 2 ---
    std::string name2 = prompt_player_name("Player 2 (Even numbers)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    if (type2 == bgf::PlayerType::HUMAN) {
        players[1] = std::make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    } else {
        players[1] = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
    }

    return players;
}

std::optional<bgf::Move<int>> NumericalBoardConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int row, col, number;
    int symbol = player.get_symbol();
    bool is_odd_player = (symbol % 2 == 1);

    // Get a read-only pointer to the board to pre-check moves
    const bgf::Board<int>* board = player.get_board_ptr();

    std::cout << "----------------------------------------\n";
    std::cout << "Player " << (is_odd_player ? 1 : 2)
              << " (" << (is_odd_player ? "Odd" : "Even") << " numbers) turn.\n";

    // We use an infinite loop that only breaks when a perfectly valid move is returned
    while (true) {

        // 1. Get Row (0-2) - MATCHES THE FRAMEWORK'S 0-BASED DISPLAY
        std::cout << "Enter row (0-2): ";
        while (!(std::cin >> row) || row < 0 || row > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter row (0-2): ";
        }

        // 2. Get Column (0-2)
        std::cout << "Enter column (0-2): ";
        while (!(std::cin >> col) || col < 0 || col > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter column (0-2): ";
        }

        // 3. PRE-CHECK: Is the cell already occupied?
        // (In NumericalBoard, 0 is the EMPTY_CELL)
        if (board->get_cell(row, col) != 0) {
            std::cout << ">> Cell (" << row << ", " << col << ") is already occupied! Please choose an empty cell.\n\n";
            continue; // Restarts the outer while(true) loop to ask for row/col again
        }

        // 4. Get Number
        std::string valid_numbers = is_odd_player ? "1, 3, 5, 7, 9" : "2, 4, 6, 8";
        std::cout << "Enter number (" << valid_numbers << "): ";

        bool number_valid = false;
        while (!number_valid) {
            // Basic input validation (range and parity)
            if (!(std::cin >> number) || number < 1 || number > 9 || (number % 2 == 0) == is_odd_player) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid number. Enter number (" << valid_numbers << "): ";
                continue;
            }

            // 5. PRE-CHECK: Is the number already used on the board?
            // Since 'used_numbers' is private in NumericalBoard, we just scan the 3x3 grid (very fast)
            bool number_used = false;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    if (board->get_cell(r, c) == number) {
                        number_used = true;
                        break;
                    }
                }
                if (number_used) break;
            }

            if (number_used) {
                std::cout << ">> Number " << number << " has already been used! Choose another.\n";
                std::cout << "Enter number (" << valid_numbers << "): ";
            } else {
                number_valid = true; // Exit the inner number loop
            }
        }

        // If we reach here, row, col, and number are 100% valid!
        // Notice we DO NOT subtract 1 anymore.
        return bgf::Move<int>(row, col, number);
    }
}