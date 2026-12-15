#pragma once
#include "BoardGame_FrameWork.h"
#include "DiamondBoard.h"
#include <optional>

class DiamondSmartAI : public bgf::Player<char> {
private:

    static constexpr int MAX_DEPTH = 4;

    int minimax(bgf::Board<char>* board, int depth, bool is_maximizing,
                int alpha, int beta, const bgf::Player<char>& ai, const bgf::Player<char>& opp);

    int evaluate_board(bgf::Board<char>* board, const bgf::Player<char>& ai, const bgf::Player<char>& opp);
public:
    DiamondSmartAI(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};