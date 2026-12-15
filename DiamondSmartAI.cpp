#include "DiamondSmartAI.h"
#include <limits>
#include <algorithm>

DiamondSmartAI::DiamondSmartAI(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int DiamondSmartAI::evaluate_board(bgf::Board<char>* board, const bgf::Player<char>& ai, const bgf::Player<char>& opp) {
     return 0;
}

int DiamondSmartAI::minimax(bgf::Board<char>* board, int depth, bool is_maximizing,
                            int alpha, int beta, const bgf::Player<char>& ai, const bgf::Player<char>& opp) {
    //terminal states (Win/Loss/Draw)
    if (board->is_win(ai)) return 1000 - depth;
    if (board->is_win(opp)) return -1000 + depth;
    if (board->is_draw(ai)) return 0;

    //depth limit: Stop searching if we looked 4 moves ahead
    if (depth >= MAX_DEPTH) {
        return evaluate_board(board, ai, opp);
    }

    char current_symbol = is_maximizing ? ai.get_symbol() : opp.get_symbol();
    std::vector<bgf::Move<char>> moves = board->get_valid_moves(current_symbol);

    if (is_maximizing) {
        int max_eval = -std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            board->update_board(move);
            int eval = minimax(board, depth + 1, false, alpha, beta, ai, opp);
            board->undo_move(move);
            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // Alpha-Beta Pruning
        }
        return max_eval;
    } else {
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            board->update_board(move);
            int eval = minimax(board, depth + 1, true, alpha, beta, ai, opp);
            board->undo_move(move);
            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return min_eval;
    }
}

std::optional<bgf::Move<char>> DiamondSmartAI::choose_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(this->get_symbol());
    if (moves.empty()) return std::nullopt;

    int best_score = -std::numeric_limits<int>::max();
    bgf::Move<char> best_move = moves[0];

    char opp_symbol = (this->get_symbol() == 'X') ? 'O' : 'X';
    bgf::Player<char> ai_player("AI", this->get_symbol(), bgf::PlayerType::AI);
    bgf::Player<char> opp_player("Opp", opp_symbol, bgf::PlayerType::RANDOM);

    ai_player.set_board_ptr(sim_board.get());
    opp_player.set_board_ptr(sim_board.get());

    int alpha = -std::numeric_limits<int>::max();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board->update_board(move);
        // Start minimax at depth 0
        int score = minimax(sim_board.get(), 0, false, alpha, beta, ai_player, opp_player);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, score);
    }
    return best_move;
}