#pragma once

#include "XO_Game.h"
class MemoryBoard : public XOBoard {// same rules XOBoard but placed symbols are hidden on display
private:
    static constexpr char empty = ' ';   // same blank used XOBoard
    static constexpr char hidden = '?';

public:
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};
