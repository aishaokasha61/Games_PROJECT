#include "MisereSmartAI.h"
#include <limits>
#include <algorithm>

MisereSmartAI::MisereSmartAI(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int MisereSmartAI::minimax(bgf::Board<char>* board, int depth, bool is_maximizing,
                           const bgf::Player<char>& ai, const bgf::Player<char>& opp) {
    // 1. Check Terminal States
    // If AI just made a line, AI loses. (Prefer losing later: -100 + depth)
    if (board->is_lose(ai)) return -100 + depth;
    // If Opponent just made a line, Opponent loses (AI wins). (Prefer winning sooner: 100 - depth)
    if (board->is_lose(opp)) return 100 - depth;
    // If board is full and no one lost, it's a draw.
    if (board->is_draw(ai)) return 0;

    char current_symbol = is_maximizing ? ai.get_symbol() : opp.get_symbol();
    std::vector<bgf::Move<char>> moves = board->get_valid_moves(current_symbol);

    if (is_maximizing) {
        int max_eval = -std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            board->update_board(move);
            int eval = minimax(board, depth + 1, false, ai, opp);
            board->undo_move(move);
            max_eval = std::max(max_eval, eval);
        }
        return max_eval;
    } else {
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            board->update_board(move);
            int eval = minimax(board, depth + 1, true, ai, opp);
            board->undo_move(move);
            min_eval = std::min(min_eval, eval);
        }
        return min_eval;
    }
}

std::optional<bgf::Move<char>> MisereSmartAI::choose_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return std::nullopt;

    // Clone the board so we don't mess up the real game while thinking
    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(this->get_symbol());
    if (moves.empty()) return std::nullopt;

    int best_score = -std::numeric_limits<int>::max();
    bgf::Move<char> best_move = moves[0];

    // Create dummy players for the minimax function to check is_lose/is_draw
    char opp_symbol = (this->get_symbol() == 'X') ? 'O' : 'X';
    bgf::Player<char> ai_player("AI", this->get_symbol(), bgf::PlayerType::AI);
    bgf::Player<char> opp_player("Opp", opp_symbol, bgf::PlayerType::RANDOM);

    ai_player.set_board_ptr(sim_board.get());
    opp_player.set_board_ptr(sim_board.get());

    for (const auto& move : moves) {
        sim_board->update_board(move);
        // After AI moves, it's the opponent's turn (minimizing)
        int score = minimax(sim_board.get(), 0, false, ai_player, opp_player);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}