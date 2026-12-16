#pragma once

#include <memory>
#include <string>
#include <vector>

enum class ControllerType {
    Human = 0,
    Random = 1,
    Smart = 2
};

enum class InputKind {
    Mark,
    Slide,
    Drop,
    Number,
    Letter,
    SUSChoice
};

struct GameDefinition {
    int id;
    std::string menuName;
    std::string title;
    std::string subtitle;
    int rows;
    int cols;
    InputKind inputKind;
    bool hasSmartAI;
    std::string rulesHint;
};

struct CellView {
    std::string text;
    bool playable = true;
    bool highlighted = false;
    int owner = 0; // 0 = empty/neutral, 1 = Player 1, 2 = Player 2
};

struct SessionSnapshot {
    int gameId = 0;
    std::string gameTitle;
    std::string statusText;
    std::string subStatusText;
    std::string p1Label;
    std::string p2Label;
    int currentTurn = 0; // 0 = Player 1, 1 = Player 2
    int rows = 3;
    int cols = 3;
    std::vector<std::vector<CellView>> cells;
    bool over = false;
    int winnerIndex = -1; // -1 = ongoing, 0 = P1, 1 = P2, 2 = Draw
    std::vector<int> availableNumbers;
    InputKind inputKind = InputKind::Mark;
};

class IGameSession {
public:
    virtual ~IGameSession() = default;
    virtual SessionSnapshot snapshot() const = 0;
    virtual bool tryHumanMove(
        int r,
        int c,
        int originR = -1,
        int originC = -1,
        char choiceChar = 0,
        int choiceNum = 0,
        std::string* errOut = nullptr
    ) = 0;
    virtual bool stepComputerTurn(std::string* errOut = nullptr) = 0;
    virtual bool isComputerTurn() const = 0;
    virtual void reset() = 0;
};

const std::vector<GameDefinition>& GetGameCatalog();

std::unique_ptr<IGameSession> CreateGameSession(
    int gameId,
    ControllerType p1Type,
    ControllerType p2Type,
    const std::string& p1Name = "",
    const std::string& p2Name = ""
);
