#pragma once
#include "BoardGame_FrameWork.h"
#include "NumericalBoard.h"
#include <iostream>
#include <optional>
#include <limits>
#include <array>

class NumericalBoardConsoleUI : public bgf::ConsoleUI<int> {
public:
    // 1. Implement player setup (returns an array of 2 players)
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;

    // 2. Implement human move input
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};