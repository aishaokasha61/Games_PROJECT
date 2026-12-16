#include "GameCatalog.h"

#include "BoardGame_FrameWork.h"
#include "DiamondBoard.h"
#include "FiveByFive_Game.h"
#include "FourByFour_Game.h"
#include "FourInARow.h"
#include "InfinityBoard.h"
#include "MemoryBoard.h"
#include "MisereBoard.h"
#include "NumericalBoard.h"
#include "Pyramid_Game.h"
#include "SUS.h"
#include "Word_Game.h"
#include "XO_Game.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <random>
#include <set>
#include <type_traits>
#include <utility>

namespace {

std::mt19937& rng() {
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

std::string DefaultPlayerName(ControllerType type, int playerNum) {
    std::string idx = std::to_string(playerNum);
    switch (type) {
        case ControllerType::Random: return "Random " + idx;
        case ControllerType::Smart:  return "Smart AI " + idx;
        case ControllerType::Human:
        default:                     return "Player " + idx;
    }
}

template <typename BoardT, typename PlayerT, typename = void>
struct HasIsLose : std::false_type {};

template <typename BoardT, typename PlayerT>
struct HasIsLose<BoardT, PlayerT, std::void_t<decltype(std::declval<BoardT*>()->is_lose(std::declval<const PlayerT&>()))>>
    : std::true_type {};

template <typename BoardT, typename PlayerT>
bool EvalLose(BoardT* board, const PlayerT& player) {
    if constexpr (HasIsLose<BoardT, PlayerT>::value) {
        return board->is_lose(player);
    } else {
        return false;
    }
}

std::string ResolveDictionaryPath() {
    const char* candidates[] = {"dic.txt", "../dic.txt", "../../dic.txt"};
    for (const char* path : candidates) {
        std::ifstream f(path);
        if (f.good()) {
            return path;
        }
    }
    return "dic.txt";
}

bool IsDiamondPlayable(int r, int c) {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

bool IsPyramidPlayable(int r, int c) {
    if (r == 0) return c == 2;
    if (r == 1) return c >= 1 && c <= 3;
    if (r == 2) return c >= 0 && c <= 4;
    return false;
}

struct CandidateMove {
    int r = -1;
    int c = -1;
    int originR = -1;
    int originC = -1;
    char ch = 0;
    int num = 0;
};

template <typename BoardT>
class CharBoardSession : public IGameSession {
public:
    CharBoardSession(
        const GameDefinition& def,
        ControllerType p1Type,
        ControllerType p2Type,
        const std::string& p1Name,
        const std::string& p2Name,
        bool isMemory = false,
        bool isPyramid = false,
        bool isDiamond = false
    )
        : def_(def),
          p1Type_(p1Type),
          p2Type_(p2Type),
          p1Name_(p1Name.empty() ? DefaultPlayerName(p1Type, 1) : p1Name),
          p2Name_(p2Name.empty() ? DefaultPlayerName(p2Type, 2) : p2Name),
          isMemory_(isMemory),
          isPyramid_(isPyramid),
          isDiamond_(isDiamond) {
        init();
    }

    void reset() override {
        init();
    }

    bool isComputerTurn() const override {
        return !over_ && activeType() != ControllerType::Human;
    }

    SessionSnapshot snapshot() const override {
        SessionSnapshot snap;
        snap.gameId = def_.id;
        snap.gameTitle = def_.title;
        snap.p1Label = p1Name_ + p1Badge();
        snap.p2Label = p2Name_ + p2Badge();
        snap.currentTurn = turn_;
        snap.rows = def_.rows;
        snap.cols = def_.cols;
        snap.over = over_;
        snap.winnerIndex = winner_;
        snap.inputKind = def_.inputKind;

        auto matrix = board_->get_board_matrix();
        snap.cells.resize(def_.rows, std::vector<CellView>(def_.cols));

        for (int r = 0; r < def_.rows; ++r) {
            for (int c = 0; c < def_.cols; ++c) {
                CellView cv;
                if (isDiamond_ && !IsDiamondPlayable(r, c)) {
                    cv.playable = false;
                    snap.cells[r][c] = cv;
                    continue;
                }
                if (isPyramid_ && !IsPyramidPlayable(r, c)) {
                    cv.playable = false;
                    snap.cells[r][c] = cv;
                    continue;
                }
                cv.playable = true;
                char raw = (r < static_cast<int>(matrix.size()) && c < static_cast<int>(matrix[r].size()))
                               ? matrix[r][c]
                               : ' ';
                if (raw == 0 || raw == ' ' || raw == '.') {
                    cv.text = "";
                    cv.owner = 0;
                } else {
                    char up = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
                    if (isMemory_ && !over_) {
                        cv.text = "?";
                        cv.owner = 0;
                    } else {
                        cv.text = std::string(1, up);
                        if (def_.inputKind == InputKind::Mark || def_.inputKind == InputKind::Slide ||
                            def_.inputKind == InputKind::Drop) {
                            cv.owner = (up == 'X') ? 1 : ((up == 'O') ? 2 : 0);
                        } else {
                            cv.owner = cellOwner_[r][c];
                        }
                    }
                }
                snap.cells[r][c] = cv;
            }
        }

        if (over_) {
            if (winner_ == 0) {
                snap.statusText = p1Name_ + " Wins!";
            } else if (winner_ == 1) {
                snap.statusText = p2Name_ + " Wins!";
            } else {
                snap.statusText = "It's a Draw!";
            }
            snap.subStatusText = "Click 'New Game' to play again or return to the menu.";
        } else {
            const std::string& activeName = (turn_ == 0) ? p1Name_ : p2Name_;
            snap.statusText = activeName + "'s Turn";
            if (activeType() != ControllerType::Human) {
                snap.subStatusText = (activeType() == ControllerType::Smart)
                                         ? "Smart AI is choosing a move..."
                                         : "Random computer is picking a move...";
            } else {
                snap.subStatusText = def_.rulesHint;
            }
        }

        return snap;
    }

    bool tryHumanMove(
        int r,
        int c,
        int originR,
        int originC,
        char choiceChar,
        int /*choiceNum*/,
        std::string* errOut
    ) override {
        if (over_) {
            if (errOut) *errOut = "Game is already over.";
            return false;
        }
        if (isComputerTurn()) {
            if (errOut) *errOut = "Wait for computer turn.";
            return false;
        }
        return applyMoveInternal(r, c, originR, originC, choiceChar, errOut);
    }

    bool stepComputerTurn(std::string* errOut) override {
        if (!isComputerTurn()) return false;
        auto moves = generateLegalMoves(turn_);
        if (moves.empty()) {
            over_ = true;
            winner_ = 2;
            return true;
        }

        CandidateMove chosen = moves[0];
        if (activeType() == ControllerType::Smart) {
            chosen = pickSmartMove(moves);
        } else {
            std::uniform_int_distribution<size_t> dist(0, moves.size() - 1);
            chosen = moves[dist(rng())];
        }

        return applyMoveInternal(chosen.r, chosen.c, chosen.originR, chosen.originC, chosen.ch, errOut);
    }

private:
    GameDefinition def_;
    ControllerType p1Type_;
    ControllerType p2Type_;
    std::string p1Name_;
    std::string p2Name_;
    bool isMemory_ = false;
    bool isPyramid_ = false;
    bool isDiamond_ = false;

    std::unique_ptr<BoardT> board_;
    std::unique_ptr<bgf::Player<char>> p1_;
    std::unique_ptr<bgf::Player<char>> p2_;
    std::vector<std::vector<int>> cellOwner_;
    int turn_ = 0;
    bool over_ = false;
    int winner_ = -1;

    ControllerType activeType() const {
        return (turn_ == 0) ? p1Type_ : p2Type_;
    }

    std::string p1Badge() const {
        if (def_.inputKind == InputKind::SUSChoice) return " (S / U)";
        if (def_.inputKind == InputKind::Letter) return " (A - Z)";
        return " (X)";
    }

    std::string p2Badge() const {
        if (def_.inputKind == InputKind::SUSChoice) return " (S / U)";
        if (def_.inputKind == InputKind::Letter) return " (A - Z)";
        return " (O)";
    }

    void init() {
        if constexpr (std::is_same_v<BoardT, WordBoard>) {
            board_ = std::make_unique<WordBoard>(ResolveDictionaryPath());
        } else {
            board_ = std::make_unique<BoardT>();
        }
        // Keep bgf::PlayerType::HUMAN for framework compatibility; turn logic is driven by p1Type_/p2Type_.
        p1_ = std::make_unique<bgf::Player<char>>(p1Name_, 'X', bgf::PlayerType::HUMAN);
        p2_ = std::make_unique<bgf::Player<char>>(p2Name_, 'O', bgf::PlayerType::HUMAN);
        cellOwner_.assign(def_.rows, std::vector<int>(def_.cols, 0));
        turn_ = 0;
        over_ = false;
        winner_ = -1;
    }

    char resolveMoveSymbol(int playerIdx, char choiceChar) const {
        if (def_.inputKind == InputKind::SUSChoice) {
            char up = static_cast<char>(std::toupper(static_cast<unsigned char>(choiceChar)));
            return (up == 'U') ? 'U' : 'S';
        }
        if (def_.inputKind == InputKind::Letter) {
            char up = static_cast<char>(std::toupper(static_cast<unsigned char>(choiceChar)));
            if (up >= 'A' && up <= 'Z') return up;
            return 0;
        }
        return (playerIdx == 0) ? 'X' : 'O';
    }

    bool applyMoveInternal(int r, int c, int originR, int originC, char choiceChar, std::string* errOut) {
        if (r < 0 || r >= def_.rows || c < 0 || c >= def_.cols) {
            if (errOut) *errOut = "Cell out of bounds.";
            return false;
        }
        if (isDiamond_ && !IsDiamondPlayable(r, c)) {
            if (errOut) *errOut = "Click inside the diamond board.";
            return false;
        }
        if (isPyramid_ && !IsPyramidPlayable(r, c)) {
            if (errOut) *errOut = "Click inside the pyramid board.";
            return false;
        }

        char sym = resolveMoveSymbol(turn_, choiceChar);
        if (sym == 0) {
            if (errOut) *errOut = "Select or type a valid letter (A-Z) first.";
            return false;
        }

        std::unique_ptr<bgf::Move<char>> mv;
        if (def_.inputKind == InputKind::Slide) {
            if (originR < 0 || originC < 0) {
                if (errOut) *errOut = "Select one of your pieces first, then click an adjacent empty cell.";
                return false;
            }
            mv = std::make_unique<bgf::Move<char>>(r, c, sym, std::make_pair(originR, originC));
        } else {
            mv = std::make_unique<bgf::Move<char>>(r, c, sym);
        }

        if (!board_->update_board(*mv)) {
            if (errOut) *errOut = "Invalid move. Try another cell.";
            return false;
        }

        if (def_.inputKind == InputKind::Slide && originR >= 0 && originC >= 0) {
            cellOwner_[originR][originC] = 0;
        }
        cellOwner_[r][c] = turn_ + 1;

        evaluateOutcome();
        if (!over_) {
            turn_ = 1 - turn_;
        }
        return true;
    }

    void evaluateOutcome() {
        bgf::Player<char>* current = (turn_ == 0) ? p1_.get() : p2_.get();
        bgf::Player<char>* other = (turn_ == 0) ? p2_.get() : p1_.get();

        if (board_->is_win(*current)) {
            over_ = true;
            winner_ = turn_;
            return;
        }
        if (EvalLose(board_.get(), *current)) {
            over_ = true;
            winner_ = 1 - turn_;
            return;
        }
        if (board_->is_win(*other)) {
            over_ = true;
            winner_ = 1 - turn_;
            return;
        }
        if (EvalLose(board_.get(), *other)) {
            over_ = true;
            winner_ = turn_;
            return;
        }
        if (board_->is_draw(*current) || board_->game_is_over(*current)) {
            over_ = true;
            winner_ = 2;
        }
    }

    std::vector<CandidateMove> generateLegalMoves(int playerIdx) const {
        std::vector<CandidateMove> list;
        auto matrix = board_->get_board_matrix();
        char mySym = (playerIdx == 0) ? 'X' : 'O';

        auto isEmpty = [&](int rr, int cc) -> bool {
            if (rr < 0 || rr >= def_.rows || cc < 0 || cc >= def_.cols) return false;
            if (isDiamond_ && !IsDiamondPlayable(rr, cc)) return false;
            if (isPyramid_ && !IsPyramidPlayable(rr, cc)) return false;
            char ch = matrix[rr][cc];
            return ch == 0 || ch == ' ' || ch == '.';
        };

        if (def_.inputKind == InputKind::Slide) {
            const int dr[4] = {-1, 1, 0, 0};
            const int dc[4] = {0, 0, -1, 1};
            for (int r = 0; r < def_.rows; ++r) {
                for (int c = 0; c < def_.cols; ++c) {
                    char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(matrix[r][c])));
                    if (ch == mySym) {
                        for (int k = 0; k < 4; ++k) {
                            int nr = r + dr[k];
                            int nc = c + dc[k];
                            if (isEmpty(nr, nc)) {
                                list.push_back({nr, nc, r, c, mySym, 0});
                            }
                        }
                    }
                }
            }
            return list;
        }

        if (def_.inputKind == InputKind::Drop) {
            for (int c = 0; c < def_.cols; ++c) {
                for (int r = def_.rows - 1; r >= 0; --r) {
                    if (isEmpty(r, c)) {
                        list.push_back({r, c, -1, -1, mySym, 0});
                        break;
                    }
                }
            }
            return list;
        }

        for (int r = 0; r < def_.rows; ++r) {
            for (int c = 0; c < def_.cols; ++c) {
                if (!isEmpty(r, c)) continue;
                if (def_.inputKind == InputKind::SUSChoice) {
                    list.push_back({r, c, -1, -1, 'S', 0});
                    list.push_back({r, c, -1, -1, 'U', 0});
                } else if (def_.inputKind == InputKind::Letter) {
                    const char commonLetters[] = "AEIOURSTLNMDG";
                    for (int i = 0; commonLetters[i] != '\0'; ++i) {
                        list.push_back({r, c, -1, -1, commonLetters[i], 0});
                    }
                } else {
                    list.push_back({r, c, -1, -1, mySym, 0});
                }
            }
        }
        return list;
    }

    CandidateMove pickSmartMove(const std::vector<CandidateMove>& moves) const {
        int centerR = def_.rows / 2;
        int centerC = def_.cols / 2;
        std::vector<CandidateMove> shuffled = moves;
        std::shuffle(shuffled.begin(), shuffled.end(), rng());

        for (const auto& m : shuffled) {
            if (m.r == centerR && m.c == centerC) {
                return m;
            }
        }
        for (const auto& m : shuffled) {
            if ((m.r == 0 || m.r == def_.rows - 1) && (m.c == 0 || m.c == def_.cols - 1)) {
                return m;
            }
        }
        return shuffled.front();
    }
};

class NumericalBoardSession : public IGameSession {
public:
    NumericalBoardSession(
        const GameDefinition& def,
        ControllerType p1Type,
        ControllerType p2Type,
        const std::string& p1Name,
        const std::string& p2Name
    )
        : def_(def),
          p1Type_(p1Type),
          p2Type_(p2Type),
          p1Name_(p1Name.empty() ? DefaultPlayerName(p1Type, 1) : p1Name),
          p2Name_(p2Name.empty() ? DefaultPlayerName(p2Type, 2) : p2Name) {
        init();
    }

    void reset() override {
        init();
    }

    bool isComputerTurn() const override {
        return !over_ && activeType() != ControllerType::Human;
    }

    SessionSnapshot snapshot() const override {
        SessionSnapshot snap;
        snap.gameId = def_.id;
        snap.gameTitle = def_.title;
        snap.p1Label = p1Name_ + " (1,3,5,7,9)";
        snap.p2Label = p2Name_ + " (2,4,6,8)";
        snap.currentTurn = turn_;
        snap.rows = 3;
        snap.cols = 3;
        snap.over = over_;
        snap.winnerIndex = winner_;
        snap.inputKind = InputKind::Number;
        snap.availableNumbers = currentAvailableNumbers();

        auto matrix = board_->get_board_matrix();
        snap.cells.resize(3, std::vector<CellView>(3));
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                CellView cv;
                int val = matrix[r][c];
                if (val == 0) {
                    cv.text = "";
                    cv.owner = 0;
                } else {
                    cv.text = std::to_string(val);
                    cv.owner = (val % 2 == 1) ? 1 : 2;
                }
                snap.cells[r][c] = cv;
            }
        }

        if (over_) {
            if (winner_ == 0) snap.statusText = p1Name_ + " Wins! (Sum = 15)";
            else if (winner_ == 1) snap.statusText = p2Name_ + " Wins! (Sum = 15)";
            else snap.statusText = "It's a Draw!";
            snap.subStatusText = "Click 'New Game' to play again or return to the menu.";
        } else {
            const std::string& activeName = (turn_ == 0) ? p1Name_ : p2Name_;
            snap.statusText = activeName + "'s Turn";
            if (activeType() != ControllerType::Human) {
                snap.subStatusText = (activeType() == ControllerType::Smart)
                                         ? "Smart AI is searching for sum = 15..."
                                         : "Random computer is picking a number...";
            } else {
                snap.subStatusText = def_.rulesHint;
            }
        }
        return snap;
    }

    bool tryHumanMove(
        int r,
        int c,
        int /*originR*/,
        int /*originC*/,
        char /*choiceChar*/,
        int choiceNum,
        std::string* errOut
    ) override {
        if (over_) {
            if (errOut) *errOut = "Game is already over.";
            return false;
        }
        if (isComputerTurn()) {
            if (errOut) *errOut = "Wait for computer turn.";
            return false;
        }
        return applyNumberMove(r, c, choiceNum, errOut);
    }

    bool stepComputerTurn(std::string* errOut) override {
        if (!isComputerTurn()) return false;
        auto avail = currentAvailableNumbers();
        if (avail.empty()) {
            over_ = true;
            winner_ = 2;
            return true;
        }

        auto matrix = board_->get_board_matrix();
        std::vector<std::pair<int, int>> empties;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (matrix[r][c] == 0) empties.emplace_back(r, c);
            }
        }
        if (empties.empty()) {
            over_ = true;
            winner_ = 2;
            return true;
        }

        if (activeType() == ControllerType::Smart) {
            for (auto [r, c] : empties) {
                for (int num : avail) {
                    auto copy = matrix;
                    copy[r][c] = num;
                    if (hasSum15(copy)) {
                        return applyNumberMove(r, c, num, errOut);
                    }
                }
            }
        }

        std::uniform_int_distribution<size_t> cellDist(0, empties.size() - 1);
        std::uniform_int_distribution<size_t> numDist(0, avail.size() - 1);
        auto [rr, cc] = empties[cellDist(rng())];
        int chosenNum = avail[numDist(rng())];
        return applyNumberMove(rr, cc, chosenNum, errOut);
    }

private:
    GameDefinition def_;
    ControllerType p1Type_;
    ControllerType p2Type_;
    std::string p1Name_;
    std::string p2Name_;

    std::unique_ptr<NumericalBoard> board_;
    std::unique_ptr<bgf::Player<int>> p1_;
    std::unique_ptr<bgf::Player<int>> p2_;
    std::set<int> used_;
    int turn_ = 0;
    bool over_ = false;
    int winner_ = -1;

    ControllerType activeType() const {
        return (turn_ == 0) ? p1Type_ : p2Type_;
    }

    void init() {
        board_ = std::make_unique<NumericalBoard>();
        // Keep bgf::PlayerType::HUMAN for framework compatibility; turn logic is driven by p1Type_/p2Type_.
        p1_ = std::make_unique<bgf::Player<int>>(p1Name_, 1, bgf::PlayerType::HUMAN);
        p2_ = std::make_unique<bgf::Player<int>>(p2Name_, 2, bgf::PlayerType::HUMAN);
        used_.clear();
        turn_ = 0;
        over_ = false;
        winner_ = -1;
    }

    std::vector<int> currentAvailableNumbers() const {
        std::vector<int> res;
        int start = (turn_ == 0) ? 1 : 2;
        for (int n = start; n <= 9; n += 2) {
            if (used_.find(n) == used_.end()) {
                res.push_back(n);
            }
        }
        return res;
    }

    static bool hasSum15(const std::vector<std::vector<int>>& m) {
        for (int i = 0; i < 3; ++i) {
            if (m[i][0] > 0 && m[i][1] > 0 && m[i][2] > 0 && m[i][0] + m[i][1] + m[i][2] == 15) return true;
            if (m[0][i] > 0 && m[1][i] > 0 && m[2][i] > 0 && m[0][i] + m[1][i] + m[2][i] == 15) return true;
        }
        if (m[0][0] > 0 && m[1][1] > 0 && m[2][2] > 0 && m[0][0] + m[1][1] + m[2][2] == 15) return true;
        if (m[0][2] > 0 && m[1][1] > 0 && m[2][0] > 0 && m[0][2] + m[1][1] + m[2][0] == 15) return true;
        return false;
    }

    bool applyNumberMove(int r, int c, int num, std::string* errOut) {
        if (r < 0 || r >= 3 || c < 0 || c >= 3) {
            if (errOut) *errOut = "Cell out of bounds.";
            return false;
        }
        if (num < 1 || num > 9 || (num % 2 == 1) != (turn_ == 0) || used_.count(num)) {
            if (errOut) *errOut = "Select one of your available numbers first.";
            return false;
        }
        bgf::Move<int> mv(r, c, num);
        if (!board_->update_board(mv)) {
            if (errOut) *errOut = "Cell is already occupied.";
            return false;
        }
        used_.insert(num);

        bgf::Player<int>* cur = (turn_ == 0) ? p1_.get() : p2_.get();
        if (board_->is_win(*cur)) {
            over_ = true;
            winner_ = turn_;
        } else if (board_->is_draw(*cur) || board_->game_is_over(*cur)) {
            over_ = true;
            winner_ = 2;
        } else {
            turn_ = 1 - turn_;
        }
        return true;
    }
};

} // namespace

const std::vector<GameDefinition>& GetGameCatalog() {
    static const std::vector<GameDefinition> catalog = {
        {1, "Classic XO", "Classic Tic-Tac-Toe (3x3)", "Align 3 marks in a row, column, or diagonal",
         3, 3, InputKind::Mark, true, "Click any empty cell to place your mark."},
        {2, "5x5 Tic-Tac-Toe", "5x5 Tic-Tac-Toe", "Score the most 3-in-a-row sequences after 24 moves",
         5, 5, InputKind::Mark, true, "Fill the board; highest count of 3-in-a-row lines wins."},
        {3, "4x4 Sliding XO", "4x4 Moving Tic-Tac-Toe", "Slide your existing pieces to align 3 in a row",
         4, 4, InputKind::Slide, true, "Step 1: Click your piece. Step 2: Click an adjacent empty cell."},
        {4, "Four-in-a-Row", "Four-in-a-Row (6x7)", "Drop discs into columns to connect 4 in a line",
         6, 7, InputKind::Drop, true, "Click any column to drop your piece to the lowest open slot."},
        {5, "Pyramid XO", "Pyramid Tic-Tac-Toe", "Align 3 marks across the 3-tier pyramid",
         3, 5, InputKind::Mark, true, "Click any valid pyramid cell to place your mark."},
        {6, "Numerical XO", "Numerical Tic-Tac-Toe", "Odd (1,3,5,7,9) vs Even (2,4,6,8) — reach sum 15",
         3, 3, InputKind::Number, true, "Select an available number below, then click an empty cell."},
        {7, "Word Tic-Tac-Toe", "Word Tic-Tac-Toe (3x3)", "Place letters to form a valid 3-letter word",
         3, 3, InputKind::Letter, true, "Pick or type a letter (A-Z), then click an empty cell."},
        {8, "Misere XO", "Misere Tic-Tac-Toe", "Avoid making 3 in a row — forcing 3 loses!",
         3, 3, InputKind::Mark, true, "Reverse rules: if you complete 3 in a row, you lose!"},
        {9, "Infinity XO", "Infinity Tic-Tac-Toe", "Oldest mark vanishes every 3 moves — no draws!",
         3, 3, InputKind::Mark, true, "After every 3rd move, the oldest piece disappears."},
        {10, "SUS Game", "SUS Word Grid (3x3)", "Place S or U to complete the most S-U-S sequences",
         3, 3, InputKind::SUSChoice, true, "Choose 'S' or 'U' below, then click an empty cell."},
        {11, "Diamond XO", "Diamond Tic-Tac-Toe", "Complete both a 3-line and a 4-line simultaneously",
         7, 7, InputKind::Mark, true, "Click inside the diamond to form both a 3-in-a-row and 4-in-a-row."},
        {12, "Memory XO", "Memory Tic-Tac-Toe", "Marks stay hidden until someone wins or draws!",
         3, 3, InputKind::Mark, true, "Remember where pieces were placed — marks hide as '?'."}
    };
    return catalog;
}

std::unique_ptr<IGameSession> CreateGameSession(
    int gameId,
    ControllerType p1Type,
    ControllerType p2Type,
    const std::string& p1Name,
    const std::string& p2Name
) {
    const auto& catalog = GetGameCatalog();
    const GameDefinition* found = &catalog[0];
    for (const auto& item : catalog) {
        if (item.id == gameId) {
            found = &item;
            break;
        }
    }

    switch (found->id) {
        case 1:  return std::make_unique<CharBoardSession<XOBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 2:  return std::make_unique<CharBoardSession<FiveByFiveBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 3:  return std::make_unique<CharBoardSession<FourByFourBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 4:  return std::make_unique<CharBoardSession<FourInARowBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 5:  return std::make_unique<CharBoardSession<PyramidBoard>>(*found, p1Type, p2Type, p1Name, p2Name, false, true, false);
        case 6:  return std::make_unique<NumericalBoardSession>(*found, p1Type, p2Type, p1Name, p2Name);
        case 7:  return std::make_unique<CharBoardSession<WordBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 8:  return std::make_unique<CharBoardSession<MisereBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 9:  return std::make_unique<CharBoardSession<InfinityBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 10: return std::make_unique<CharBoardSession<SUSBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
        case 11: return std::make_unique<CharBoardSession<DiamondBoard>>(*found, p1Type, p2Type, p1Name, p2Name, false, false, true);
        case 12: return std::make_unique<CharBoardSession<MemoryBoard>>(*found, p1Type, p2Type, p1Name, p2Name, true, false, false);
        default: return std::make_unique<CharBoardSession<XOBoard>>(*found, p1Type, p2Type, p1Name, p2Name);
    }
}
