#define NOMINMAX
#include <windows.h>

#include "GameCatalog.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr UINT_PTR kAiTimerId = 101;
constexpr UINT kAiDelayMs = 340;

const COLORREF kColBg         = RGB(246, 241, 232);
const COLORREF kColSurface    = RGB(255, 253, 249);
const COLORREF kColHeader     = RGB(34, 45, 58);
const COLORREF kColTextDark   = RGB(31, 41, 51);
const COLORREF kColTextMuted  = RGB(97, 110, 124);
const COLORREF kColBorder     = RGB(214, 206, 193);
const COLORREF kColRust       = RGB(196, 82, 48);
const COLORREF kColRustSoft   = RGB(251, 235, 229);
const COLORREF kColOlive      = RGB(45, 112, 98);
const COLORREF kColOliveSoft  = RGB(228, 243, 239);
const COLORREF kColGold       = RGB(230, 173, 55);
const COLORREF kColGoldSoft   = RGB(253, 244, 221);
const COLORREF kColHover      = RGB(238, 232, 221);

struct HitRegion {
    RECT rect{};
    int actionType = 0; // 1=p1Type, 7=p2Type, 2=gameCard, 3=back, 4=reset, 5=cell, 6=optionBtn
    int valueA = 0;
    int valueB = 0;
};

struct AppState {
    bool inGame = false;
    ControllerType p1Type = ControllerType::Human;
    ControllerType p2Type = ControllerType::Human;
    int activeGameId = 1;
    std::unique_ptr<IGameSession> session;
    SessionSnapshot snap;

    int selectedOriginR = -1;
    int selectedOriginC = -1;
    int selectedNumber = 0;
    char selectedChar = 'S';
    std::string feedbackMsg;

    POINT mousePt{-1, -1};
    std::vector<HitRegion> regions;

    HFONT fontTitle = nullptr;
    HFONT fontSubtitle = nullptr;
    HFONT fontCardTitle = nullptr;
    HFONT fontBody = nullptr;
    HFONT fontSmall = nullptr;
    HFONT fontPiece = nullptr;
};

AppState g_app;

const char* ControllerShortLabel(ControllerType t) {
    switch (t) {
        case ControllerType::Random: return "Random";
        case ControllerType::Smart:  return "Smart AI";
        case ControllerType::Human:
        default:                     return "Human";
    }
}

void InitFonts() {
    g_app.fontTitle = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_app.fontSubtitle = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_app.fontCardTitle = CreateFontA(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_app.fontBody = CreateFontA(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_app.fontSmall = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_app.fontPiece = CreateFontA(34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

void CleanupFonts() {
    if (g_app.fontTitle) DeleteObject(g_app.fontTitle);
    if (g_app.fontSubtitle) DeleteObject(g_app.fontSubtitle);
    if (g_app.fontCardTitle) DeleteObject(g_app.fontCardTitle);
    if (g_app.fontBody) DeleteObject(g_app.fontBody);
    if (g_app.fontSmall) DeleteObject(g_app.fontSmall);
    if (g_app.fontPiece) DeleteObject(g_app.fontPiece);
}

void DrawRoundBox(HDC hdc, const RECT& r, COLORREF fill, COLORREF border, int radius = 12, int borderWidth = 1) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, borderWidth, border);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void DrawCenteredText(HDC hdc, const std::string& text, RECT r, HFONT font, COLORREF color, UINT extraFlags = 0) {
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    DrawTextA(hdc, text.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | extraFlags);
    SelectObject(hdc, oldFont);
}

void DrawLeftText(HDC hdc, const std::string& text, RECT r, HFONT font, COLORREF color, bool wordWrap = false) {
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    UINT flags = DT_LEFT | (wordWrap ? DT_WORDBREAK : (DT_VCENTER | DT_SINGLELINE));
    DrawTextA(hdc, text.c_str(), -1, &r, flags);
    SelectObject(hdc, oldFont);
}

bool PtIn(const RECT& r, POINT p) {
    return PtInRect(&r, p) != FALSE;
}

void ScheduleComputerMoveIfNeeded(HWND hwnd) {
    if (g_app.inGame && g_app.session && !g_app.snap.over && g_app.session->isComputerTurn()) {
        SetTimer(hwnd, kAiTimerId, kAiDelayMs, nullptr);
    }
}

void SyncDefaultsForTurn() {
    if (!g_app.session) return;
    g_app.snap = g_app.session->snapshot();
    g_app.selectedOriginR = -1;
    g_app.selectedOriginC = -1;

    if (g_app.snap.inputKind == InputKind::Number) {
        if (!g_app.snap.availableNumbers.empty()) {
            if (std::find(g_app.snap.availableNumbers.begin(), g_app.snap.availableNumbers.end(), g_app.selectedNumber) ==
                g_app.snap.availableNumbers.end()) {
                g_app.selectedNumber = g_app.snap.availableNumbers.front();
            }
        } else {
            g_app.selectedNumber = 0;
        }
    } else if (g_app.snap.inputKind == InputKind::SUSChoice) {
        if (g_app.selectedChar != 'S' && g_app.selectedChar != 'U') {
            g_app.selectedChar = 'S';
        }
    } else if (g_app.snap.inputKind == InputKind::Letter) {
        if (g_app.selectedChar < 'A' || g_app.selectedChar > 'Z') {
            g_app.selectedChar = 'A';
        }
    }
}

void StartGame(HWND hwnd, int gameId) {
    KillTimer(hwnd, kAiTimerId);
    g_app.activeGameId = gameId;
    g_app.session = CreateGameSession(gameId, g_app.p1Type, g_app.p2Type);
    g_app.inGame = true;
    g_app.feedbackMsg.clear();
    g_app.selectedChar = (gameId == 10) ? 'S' : 'A';
    g_app.selectedNumber = 1;
    SyncDefaultsForTurn();
    InvalidateRect(hwnd, nullptr, FALSE);
    ScheduleComputerMoveIfNeeded(hwnd);
}

void RenderSelectorPanel(
    HDC hdc,
    int x,
    int y,
    int w,
    int h,
    const std::string& label,
    ControllerType selected,
    COLORREF accent,
    COLORREF accentSoft,
    int actionType
) {
    RECT panel{x, y, x + w, y + h};
    DrawRoundBox(hdc, panel, kColSurface, kColBorder, 12, 1);

    RECT lblRect{x + 12, y + 5, x + w - 12, y + 23};
    DrawLeftText(hdc, label, lblRect, g_app.fontSmall, accent);

    const char* opts[3] = {"Human", "Random", "Smart AI"};
    int innerPad = 10;
    int btnGap = 8;
    int btnW = std::max(60, (w - innerPad * 2 - btnGap * 2) / 3);
    int btnY = y + 26;
    int btnH = h - 34;

    for (int i = 0; i < 3; ++i) {
        int bx = x + innerPad + i * (btnW + btnGap);
        RECT b{bx, btnY, bx + btnW, btnY + btnH};
        bool active = (static_cast<int>(selected) == i);
        bool hovered = PtIn(b, g_app.mousePt);
        COLORREF fill = active ? accent : (hovered ? accentSoft : kColBg);
        COLORREF border = active ? accent : (hovered ? accent : kColBorder);
        COLORREF txt = active ? RGB(255, 255, 255) : kColTextDark;
        DrawRoundBox(hdc, b, fill, border, 8, active ? 2 : 1);
        DrawCenteredText(hdc, opts[i], b, g_app.fontBody, txt);
        g_app.regions.push_back({b, actionType, i, 0});
    }
}

void RenderHome(HDC hdc, int width, int height) {
    g_app.regions.clear();

    // Top banner
    RECT headerRect{0, 0, width, 80};
    HBRUSH hdrBrush = CreateSolidBrush(kColHeader);
    FillRect(hdc, &headerRect, hdrBrush);
    DeleteObject(hdrBrush);

    RECT titleRect{28, 12, std::max(300, width - 300), 44};
    DrawLeftText(hdc, "Board Games Studio  |  CS213 Project", titleRect, g_app.fontTitle, RGB(255, 255, 255));
    RECT subRect{28, 46, std::max(300, width - 300), 70};
    DrawLeftText(hdc, "Choose Player 1 and Player 2 modes, then click any game card to launch.", subRect, g_app.fontSmall, RGB(203, 213, 225));

    // Active matchup badge on the right side of the header
    std::string matchup = std::string(ControllerShortLabel(g_app.p1Type)) + "  vs  " + ControllerShortLabel(g_app.p2Type);
    RECT badgeRect{width - 282, 21, width - 28, 59};
    DrawRoundBox(hdc, badgeRect, RGB(49, 64, 80), RGB(90, 110, 130), 10, 1);
    DrawCenteredText(hdc, matchup, badgeRect, g_app.fontBody, kColGold);

    // Dual selector panels: Player 1 & Player 2
    int marginX = 28;
    int vsGap = 56;
    int panelW = std::min(520, std::max(300, (width - marginX * 2 - vsGap) / 2));
    int totalRowW = panelW * 2 + vsGap;
    int leftX = (width - totalRowW) / 2;
    int rightX = leftX + panelW + vsGap;
    int panelY = 92;
    int panelH = 68;

    RenderSelectorPanel(hdc, leftX, panelY, panelW, panelH, "Player 1  (X  /  Odd)", g_app.p1Type, kColRust, kColRustSoft, 1);
    RenderSelectorPanel(hdc, rightX, panelY, panelW, panelH, "Player 2  (O  /  Even)", g_app.p2Type, kColOlive, kColOliveSoft, 7);

    RECT vsRect{leftX + panelW + 6, panelY + 18, rightX - 6, panelY + 50};
    DrawCenteredText(hdc, "VS", vsRect, g_app.fontCardTitle, kColTextMuted);

    // 4x3 grid of 12 games
    const auto& catalog = GetGameCatalog();
    int cols = 4;
    int rows = 3;
    int topY = 174;
    int bottomMargin = 20;
    int cardGap = 14;

    int availW = std::max(600, width - marginX * 2 - cardGap * (cols - 1));
    int availH = std::max(340, height - topY - bottomMargin - cardGap * (rows - 1));
    int cardW = availW / cols;
    int cardH = availH / rows;

    for (size_t idx = 0; idx < catalog.size(); ++idx) {
        int rIdx = static_cast<int>(idx) / cols;
        int cIdx = static_cast<int>(idx) % cols;
        int x = marginX + cIdx * (cardW + cardGap);
        int y = topY + rIdx * (cardH + cardGap);
        RECT card{x, y, x + cardW, y + cardH};

        bool hovered = PtIn(card, g_app.mousePt);
        DrawRoundBox(hdc, card, hovered ? kColGoldSoft : kColSurface, hovered ? kColRust : kColBorder, 14, hovered ? 2 : 1);

        RECT badge{x + 14, y + 12, x + 78, y + 34};
        COLORREF badgeCol = (idx % 2 == 0) ? kColRustSoft : kColOliveSoft;
        COLORREF badgeTxt = (idx % 2 == 0) ? kColRust : kColOlive;
        DrawRoundBox(hdc, badge, badgeCol, badgeCol, 6, 1);
        std::string dimStr = std::to_string(catalog[idx].rows) + "x" + std::to_string(catalog[idx].cols);
        DrawCenteredText(hdc, dimStr, badge, g_app.fontSmall, badgeTxt);

        RECT cTitle{x + 14, y + 42, x + cardW - 14, y + 68};
        DrawLeftText(hdc, catalog[idx].menuName, cTitle, g_app.fontCardTitle, kColTextDark);

        RECT cSub{x + 14, y + 70, x + cardW - 14, y + cardH - 10};
        DrawLeftText(hdc, catalog[idx].subtitle, cSub, g_app.fontSmall, kColTextMuted, true);

        g_app.regions.push_back({card, 2, catalog[idx].id, 0});
    }
}

void RenderGame(HDC hdc, int width, int height) {
    g_app.regions.clear();
    const auto& snap = g_app.snap;
    bool isBotTurn = (g_app.session && g_app.session->isComputerTurn());

    // Top bar
    RECT headerRect{0, 0, width, 74};
    HBRUSH hdrBrush = CreateSolidBrush(kColHeader);
    FillRect(hdc, &headerRect, hdrBrush);
    DeleteObject(hdrBrush);

    RECT backBtn{20, 17, 165, 57};
    bool backHover = PtIn(backBtn, g_app.mousePt);
    DrawRoundBox(hdc, backBtn, backHover ? RGB(64, 82, 102) : RGB(49, 64, 80), RGB(90, 110, 130), 10, 1);
    DrawCenteredText(hdc, "<  All Games", backBtn, g_app.fontBody, RGB(255, 255, 255));
    g_app.regions.push_back({backBtn, 3, 0, 0});

    RECT resetBtn{width - 165, 17, width - 20, 57};
    bool resetHover = PtIn(resetBtn, g_app.mousePt);
    DrawRoundBox(hdc, resetBtn, resetHover ? RGB(215, 96, 60) : kColRust, kColRust, 10, 1);
    DrawCenteredText(hdc, "New Game", resetBtn, g_app.fontBody, RGB(255, 255, 255));
    g_app.regions.push_back({resetBtn, 4, 0, 0});

    RECT titleRect{185, 14, width - 185, 60};
    DrawCenteredText(hdc, snap.gameTitle, titleRect, g_app.fontTitle, RGB(255, 255, 255));

    // Player badges & Status card
    int panelW = std::min(880, std::max(400, width - 48));
    int panelX = (width - panelW) / 2;
    int pBoxW = std::min(245, std::max(120, (panelW - 220) / 2));

    RECT p1Box{panelX, 88, panelX + pBoxW, 132};
    bool p1Active = (!snap.over && snap.currentTurn == 0);
    DrawRoundBox(hdc, p1Box, p1Active ? kColRustSoft : kColSurface, p1Active ? kColRust : kColBorder, 10, p1Active ? 2 : 1);
    DrawCenteredText(hdc, snap.p1Label, p1Box, g_app.fontBody, kColRust);

    RECT p2Box{panelX + panelW - pBoxW, 88, panelX + panelW, 132};
    bool p2Active = (!snap.over && snap.currentTurn == 1);
    DrawRoundBox(hdc, p2Box, p2Active ? kColOliveSoft : kColSurface, p2Active ? kColOlive : kColBorder, 10, p2Active ? 2 : 1);
    DrawCenteredText(hdc, snap.p2Label, p2Box, g_app.fontBody, kColOlive);

    RECT statusBox{panelX + pBoxW + 12, 88, panelX + panelW - pBoxW - 12, 132};
    COLORREF stFill = snap.over ? kColGoldSoft : kColSurface;
    COLORREF stBorder = snap.over ? kColGold : kColBorder;
    DrawRoundBox(hdc, statusBox, stFill, stBorder, 10, snap.over ? 2 : 1);
    DrawCenteredText(hdc, snap.statusText, statusBox, g_app.fontCardTitle, kColTextDark);

    // Sub-status / hint / error feedback
    RECT hintRect{24, 140, width - 24, 166};
    std::string bottomHint = g_app.feedbackMsg.empty() ? snap.subStatusText : g_app.feedbackMsg;
    COLORREF hintCol = g_app.feedbackMsg.empty() ? kColTextMuted : kColRust;
    DrawCenteredText(hdc, bottomHint, hintRect, g_app.fontSmall, hintCol);

    // Show interactive picker tray only if at least one human player is participating
    bool anyHuman = (g_app.p1Type == ControllerType::Human || g_app.p2Type == ControllerType::Human);
    bool hasPicker = !snap.over && anyHuman &&
        (snap.inputKind == InputKind::Number || snap.inputKind == InputKind::SUSChoice || snap.inputKind == InputKind::Letter);
    int pickerTrayH = hasPicker ? 92 : 20;

    // Board area
    int boardTop = 176;
    int boardBottom = height - pickerTrayH - 16;
    int availBoardH = std::max(220, boardBottom - boardTop);
    int availBoardW = std::max(220, width - 80);

    int cellGap = (snap.rows >= 6) ? 6 : 10;
    int cellSize = std::min(
        (availBoardW - cellGap * (snap.cols - 1)) / std::max(1, snap.cols),
        (availBoardH - cellGap * (snap.rows - 1)) / std::max(1, snap.rows)
    );
    cellSize = std::max(38, std::min(cellSize, 118));

    int totalW = cellSize * snap.cols + cellGap * (snap.cols - 1);
    int totalH = cellSize * snap.rows + cellGap * (snap.rows - 1);
    int startX = (width - totalW) / 2;
    int startY = boardTop + (availBoardH - totalH) / 2;

    for (int r = 0; r < snap.rows; ++r) {
        for (int c = 0; c < snap.cols; ++c) {
            const auto& cv = snap.cells[r][c];
            if (!cv.playable) continue;

            int x = startX + c * (cellSize + cellGap);
            int y = startY + r * (cellSize + cellGap);
            RECT cellR{x, y, x + cellSize, y + cellSize};

            bool isOrigin = (snap.inputKind == InputKind::Slide && r == g_app.selectedOriginR && c == g_app.selectedOriginC);
            bool hovered = (!snap.over && !isBotTurn && PtIn(cellR, g_app.mousePt));

            COLORREF fill = kColSurface;
            COLORREF border = kColBorder;
            int bWidth = 1;

            if (isOrigin) {
                fill = kColGoldSoft;
                border = kColGold;
                bWidth = 3;
            } else if (cv.owner == 1) {
                fill = kColRustSoft;
                border = kColRust;
                bWidth = 2;
            } else if (cv.owner == 2) {
                fill = kColOliveSoft;
                border = kColOlive;
                bWidth = 2;
            } else if (hovered) {
                fill = kColHover;
                border = kColTextMuted;
            }

            DrawRoundBox(hdc, cellR, fill, border, 12, bWidth);

            if (!cv.text.empty()) {
                COLORREF txtCol = (cv.owner == 1) ? kColRust : ((cv.owner == 2) ? kColOlive : kColTextDark);
                DrawCenteredText(hdc, cv.text, cellR, g_app.fontPiece, txtCol);
            }

            g_app.regions.push_back({cellR, 5, r, c});
        }
    }

    // Bottom interactive picker bar
    if (hasPicker) {
        int trayY = height - pickerTrayH;
        if (snap.inputKind == InputKind::Number) {
            int count = static_cast<int>(snap.availableNumbers.size());
            int btnW = 54;
            int btnH = 48;
            int gap = 12;
            int totW = count * btnW + std::max(0, count - 1) * gap;
            int sx = (width - totW) / 2;
            for (int i = 0; i < count; ++i) {
                int val = snap.availableNumbers[i];
                RECT b{sx + i * (btnW + gap), trayY + 12, sx + i * (btnW + gap) + btnW, trayY + 12 + btnH};
                bool sel = (g_app.selectedNumber == val);
                DrawRoundBox(hdc, b, sel ? kColRust : kColSurface, sel ? kColRust : kColBorder, 10, sel ? 2 : 1);
                DrawCenteredText(hdc, std::to_string(val), b, g_app.fontCardTitle, sel ? RGB(255, 255, 255) : kColTextDark);
                if (!isBotTurn) {
                    g_app.regions.push_back({b, 6, val, 0});
                }
            }
        } else if (snap.inputKind == InputKind::SUSChoice) {
            const char opts[2] = {'S', 'U'};
            int btnW = 90;
            int btnH = 48;
            int gap = 18;
            int totW = btnW * 2 + gap;
            int sx = (width - totW) / 2;
            for (int i = 0; i < 2; ++i) {
                RECT b{sx + i * (btnW + gap), trayY + 12, sx + i * (btnW + gap) + btnW, trayY + 12 + btnH};
                bool sel = (g_app.selectedChar == opts[i]);
                DrawRoundBox(hdc, b, sel ? kColOlive : kColSurface, sel ? kColOlive : kColBorder, 10, sel ? 2 : 1);
                DrawCenteredText(hdc, std::string(1, opts[i]), b, g_app.fontCardTitle, sel ? RGB(255, 255, 255) : kColTextDark);
                if (!isBotTurn) {
                    g_app.regions.push_back({b, 6, opts[i], 0});
                }
            }
        } else if (snap.inputKind == InputKind::Letter) {
            int btnW = 30;
            int btnH = 32;
            int gap = 5;
            for (int i = 0; i < 26; ++i) {
                int row = i / 13;
                int col = i % 13;
                int rowW = 13 * btnW + 12 * gap;
                int sx = (width - rowW) / 2 + col * (btnW + gap);
                int sy = trayY + 6 + row * (btnH + 6);
                char ch = static_cast<char>('A' + i);
                RECT b{sx, sy, sx + btnW, sy + btnH};
                bool sel = (g_app.selectedChar == ch);
                DrawRoundBox(hdc, b, sel ? kColRust : kColSurface, sel ? kColRust : kColBorder, 6, sel ? 2 : 1);
                DrawCenteredText(hdc, std::string(1, ch), b, g_app.fontSmall, sel ? RGB(255, 255, 255) : kColTextDark);
                if (!isBotTurn) {
                    g_app.regions.push_back({b, 6, ch, 0});
                }
            }
        }
    }
}

void HandleCellClick(HWND hwnd, int r, int c) {
    if (!g_app.session || g_app.snap.over || g_app.session->isComputerTurn()) return;
    g_app.feedbackMsg.clear();

    if (g_app.snap.inputKind == InputKind::Slide) {
        int myOwner = g_app.snap.currentTurn + 1;
        const auto& cell = g_app.snap.cells[r][c];
        if (cell.owner == myOwner) {
            g_app.selectedOriginR = r;
            g_app.selectedOriginC = c;
            g_app.feedbackMsg = "Piece selected. Now click an adjacent empty square.";
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
        if (g_app.selectedOriginR < 0) {
            g_app.feedbackMsg = "Click one of your own pieces first to move it.";
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
    }

    std::string err;
    bool ok = g_app.session->tryHumanMove(
        r,
        c,
        g_app.selectedOriginR,
        g_app.selectedOriginC,
        g_app.selectedChar,
        g_app.selectedNumber,
        &err
    );

    if (!ok) {
        g_app.feedbackMsg = err;
        InvalidateRect(hwnd, nullptr, FALSE);
        return;
    }

    SyncDefaultsForTurn();
    InvalidateRect(hwnd, nullptr, FALSE);
    ScheduleComputerMoveIfNeeded(hwnd);
}

void HandleClick(HWND hwnd, POINT pt) {
    for (const auto& reg : g_app.regions) {
        if (!PtIn(reg.rect, pt)) continue;

        if (!g_app.inGame) {
            if (reg.actionType == 1) {
                g_app.p1Type = static_cast<ControllerType>(reg.valueA);
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            if (reg.actionType == 7) {
                g_app.p2Type = static_cast<ControllerType>(reg.valueA);
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            if (reg.actionType == 2) {
                StartGame(hwnd, reg.valueA);
                return;
            }
        } else {
            if (reg.actionType == 3) {
                KillTimer(hwnd, kAiTimerId);
                g_app.inGame = false;
                g_app.feedbackMsg.clear();
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            if (reg.actionType == 4) {
                StartGame(hwnd, g_app.activeGameId);
                return;
            }
            if (reg.actionType == 6) {
                if (g_app.snap.inputKind == InputKind::Number) {
                    g_app.selectedNumber = reg.valueA;
                } else {
                    g_app.selectedChar = static_cast<char>(reg.valueA);
                }
                g_app.feedbackMsg.clear();
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }
            if (reg.actionType == 5) {
                HandleCellClick(hwnd, reg.valueA, reg.valueB);
                return;
            }
        }
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            InitFonts();
            return 0;

        case WM_MOUSEMOVE: {
            g_app.mousePt.x = static_cast<short>(LOWORD(lParam));
            g_app.mousePt.y = static_cast<short>(HIWORD(lParam));
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            HandleClick(hwnd, pt);
            return 0;
        }

        case WM_CHAR: {
            if (g_app.inGame && !g_app.snap.over && g_app.session && !g_app.session->isComputerTurn()) {
                char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(wParam)));
                if (g_app.snap.inputKind == InputKind::Letter && ch >= 'A' && ch <= 'Z') {
                    g_app.selectedChar = ch;
                    g_app.feedbackMsg.clear();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (g_app.snap.inputKind == InputKind::SUSChoice && (ch == 'S' || ch == 'U')) {
                    g_app.selectedChar = ch;
                    g_app.feedbackMsg.clear();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (g_app.snap.inputKind == InputKind::Number && ch >= '1' && ch <= '9') {
                    int num = ch - '0';
                    if (std::find(g_app.snap.availableNumbers.begin(), g_app.snap.availableNumbers.end(), num) !=
                        g_app.snap.availableNumbers.end()) {
                        g_app.selectedNumber = num;
                        g_app.feedbackMsg.clear();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                }
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == kAiTimerId) {
                KillTimer(hwnd, kAiTimerId);
                if (g_app.inGame && g_app.session && g_app.session->isComputerTurn()) {
                    std::string err;
                    bool moved = g_app.session->stepComputerTurn(&err);
                    SyncDefaultsForTurn();
                    if (!moved && !err.empty()) {
                        g_app.feedbackMsg = err;
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    if (moved) {
                        ScheduleComputerMoveIfNeeded(hwnd);
                    }
                }
            }
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT rc;
            GetClientRect(hwnd, &rc);
            int width = std::max(1L, rc.right - rc.left);
            int height = std::max(1L, rc.bottom - rc.top);

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

            HBRUSH bgBrush = CreateSolidBrush(kColBg);
            FillRect(memDC, &rc, bgBrush);
            DeleteObject(bgBrush);

            if (!g_app.inGame) {
                RenderHome(memDC, width, height);
            } else {
                RenderGame(memDC, width, height);
            }

            BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, kAiTimerId);
            CleanupFonts();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* kClassName = "BoardGamesStudioWnd";

    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;

    if (!RegisterClassExA(&wc)) {
        return 1;
    }

    HWND hwnd = CreateWindowExA(
        0,
        kClassName,
        "Board Games Arcade - CS213",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1040,
        740,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return static_cast<int>(msg.wParam);
}
