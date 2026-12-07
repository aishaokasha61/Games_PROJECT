#include "MemoryBoard.h"

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;

    for (auto& row : display) {
        for (auto& cell : row) {
            if (cell != empty) {
                cell = hidden;
            }
        }
    }
    return display;
}