#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
private:
    static constexpr int BOARD_SIZE = 3;

    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
