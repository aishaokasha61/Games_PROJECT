#pragma once
#include "BoardGame_FrameWork.h"
#include <array>
#include <memory>
#include <optional>
#include <string>

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
private:
    static constexpr int CELL_WIDTH = 3;
    static constexpr int BOARD_SIZE = 3;

    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
