#pragma once
#include "BoardGame_FrameWork.h"
#include "MisereBoard.h"
#include <optional>

class MisereSmartAI : public bgf::Player<char> {
private:
    int minimax(bgf::Board<char>* board, int depth, bool is_maximizing,
                const bgf::Player<char>& ai, const bgf::Player<char>& opp);

public:
    MisereSmartAI(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};