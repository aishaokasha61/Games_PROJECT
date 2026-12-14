#pragma once
#include "BoardGame_FrameWork.h"
#include <array>
#include <memory>
#include <optional>

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);
public:
    DiamondConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};