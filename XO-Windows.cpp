#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <memory>
#include <string>
#include <vector>

// Framework and the 11 game headers
#include "BoardGame_Framework.h"
#include "InfinityXO_Game.h"
#include "NumericalBoard_update.h"
#include "FourByFourBoard.h"
#include "PyramidBoard.H"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "XO5x5_Game.h"
#include "WordXO_Game.h"
#include "MemoryXO_Game.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"

namespace {

enum class GameId {
    INFINITY_XO = 0,
    NUMERICAL_XO,
    FOUR_BY_FOUR_XO,
    PYRAMID_XO,
    SUS_XO,
    FOUR_IN_A_ROW,
    WORD_XO,
    MEMORY_XO,
    XO_5X5,
    MISERE_XO,
    DIAMOND_XO
};

struct GameInfo {
    GameId id;
    const char* title;
    bool hasAI;  
};

constexpr std::array<GameInfo, 11> kGames = {{
    { GameId::INFINITY_XO,    "1. Infinity X-O (3x3)",            true  },
    { GameId::NUMERICAL_XO,   "2. Numerical Tic-Tac-Toe (3x3)",   false },
    { GameId::FOUR_BY_FOUR_XO, "3. Four-by-Four X-O (4x4)",        true  },
    { GameId::PYRAMID_XO,     "4. Pyramid X-O (3x5)",             true  },
    { GameId::SUS_XO,         "5. SUS (3x3)",                     true  },
    { GameId::FOUR_IN_A_ROW,  "6. Four-in-a-row (6x7)",           true  },
    { GameId::WORD_XO,        "7. Word Tic-Tac-Toe (3x3)",        true  },
    { GameId::MEMORY_XO,      "8. Memory Tic-Tac-Toe (3x3)",      true  },
    { GameId::XO_5X5,         "9. 5x5 X-O (5x5)",                 true  },
    { GameId::MISERE_XO,      "10. Misere Tic-Tac-Toe (3x3)",       true  },
    { GameId::DIAMOND_XO,     "11. Diamond Tic-Tac-Toe (5x5)",      true  }
}};

constexpr int IDC_GAME_COMBO = 10;
constexpr int IDC_BTN_MODE_A   = 11; 
constexpr int IDC_BTN_MODE_B   = 12; 
constexpr int IDC_CELL_BASE    = 100;

HWND g_gameCombo = nullptr;
HWND g_btnModeA = nullptr;
HWND g_btnModeB = nullptr;
HWND g_cells[6][7] = {};
HWND g_statusText = nullptr;
HFONT g_bigFont = nullptr;
HFONT g_uiFont = nullptr;

GameId g_currentGame = GameId::INFINITY_XO;
bool g_vsSecondMode = true; 

std::unique_ptr<bgf::GameEngine<char>> g_game_char;
std::unique_ptr<bgf::GameEngine<int>> g_game_num;

char g_susSymP1 = 'S';
char g_susSymP2 = 'U';
int g_selRow = -1;
int g_selCol = -1;

struct TextPromptData {
    std::string title;
    std::string prompt;
    bool digitsOnly = false;
    int maxLen = 32;
    std::string result;
    bool ok = false;
};

INT_PTR CALLBACK TextPromptDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INITDIALOG: {
        SetWindowLongPtrA(hDlg, GWLP_USERDATA, lParam);
        auto* data = reinterpret_cast<TextPromptData*>(lParam);
        SetWindowTextA(hDlg, data->title.c_str());
        if (HWND lbl = GetDlgItem(hDlg, 1001)) {
            SetWindowTextA(lbl, data->prompt.c_str());
        }
        if (HWND edit = GetDlgItem(hDlg, 1002)) {
            SendMessageA(edit, EM_SETLIMITTEXT, static_cast<WPARAM>(data->maxLen), 0);
            SetFocus(edit);
        }
        return FALSE;
    }
    case WM_COMMAND: {
        auto* data = reinterpret_cast<TextPromptData*>(GetWindowLongPtrA(hDlg, GWLP_USERDATA));
        int id = LOWORD(wParam);
        if (id == IDOK) {
            char buf[64] = {};
            GetDlgItemTextA(hDlg, 1002, buf, sizeof(buf));
            data->result = buf;
            data->ok = true;
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL) {
            data->ok = false;
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    }
    return FALSE;
}

bool PromptText(HWND hwnd, const std::string& title, const std::string& prompt,
                bool digitsOnly, int maxLen, std::string& outText) {
    alignas(4) unsigned char dlgBuf[512] = {};
    auto* hdr = reinterpret_cast<DLGTEMPLATE*>(dlgBuf);
    hdr->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    hdr->cdit = 4;
    hdr->cx = 175;
    hdr->cy = 78;

    unsigned char* ptr = dlgBuf + sizeof(DLGTEMPLATE);
    *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
    *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
    int tLen = MultiByteToWideChar(CP_ACP, 0, title.c_str(), -1,
        reinterpret_cast<LPWSTR>(ptr), 48);
    ptr += tLen * sizeof(wchar_t);
    ptr = reinterpret_cast<unsigned char*>((reinterpret_cast<uintptr_t>(ptr) + 3) & ~3);

    auto addItem = [&](WORD id, LPCSTR cls, LPCSTR text, short x, short y, short cx, short cy, DWORD style) {
        auto* item = reinterpret_cast<DLGITEMTEMPLATE*>(ptr);
        item->style = style | WS_CHILD | WS_VISIBLE;
        item->x = x; item->y = y; item->cx = cx; item->cy = cy;
        item->id = id;
        ptr += sizeof(DLGITEMTEMPLATE);

        if (std::string(cls) == "STATIC") {
            *reinterpret_cast<WORD*>(ptr) = 0xFFFF; ptr += 2;
            *reinterpret_cast<WORD*>(ptr) = 0x0082; ptr += 2;
        } else if (std::string(cls) == "EDIT") {
            *reinterpret_cast<WORD*>(ptr) = 0xFFFF; ptr += 2;
            *reinterpret_cast<WORD*>(ptr) = 0x0081; ptr += 2;
        } else if (std::string(cls) == "BUTTON") {
            *reinterpret_cast<WORD*>(ptr) = 0xFFFF; ptr += 2;
            *reinterpret_cast<WORD*>(ptr) = 0x0080; ptr += 2;
        }

        int sLen = MultiByteToWideChar(CP_ACP, 0, text, -1,
            reinterpret_cast<LPWSTR>(ptr), 128);
        ptr += sLen * sizeof(wchar_t);

        *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
        ptr = reinterpret_cast<unsigned char*>((reinterpret_cast<uintptr_t>(ptr) + 3) & ~3);
    };

    DWORD editStyle = WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL;
    if (digitsOnly) editStyle |= ES_NUMBER;

    addItem(1001, "STATIC", prompt.c_str(), 10, 10, 155, 16, SS_LEFT);
    addItem(1002, "EDIT", "", 10, 30, 155, 14, editStyle);
    addItem(IDOK, "BUTTON", "OK", 38, 52, 46, 16, BS_DEFPUSHBUTTON | WS_TABSTOP);
    addItem(IDCANCEL, "BUTTON", "Cancel", 90, 52, 46, 16, BS_PUSHBUTTON | WS_TABSTOP);

    TextPromptData data{ title, prompt, digitsOnly, maxLen, "", false };
    DialogBoxIndirectParamA(GetModuleHandleA(nullptr), hdr, hwnd,
        TextPromptDlgProc, reinterpret_cast<LPARAM>(&data));

    if (!data.ok) return false;
    outText = data.result;
    return true;
}

bool PromptNumber(HWND hwnd, const std::string& prompt, int& outNum) {
    std::string raw;
    if (!PromptText(hwnd, "Numerical Move", prompt, true, 4, raw)) return false;
    try {
        outNum = std::stoi(raw);
        return true;
    } catch (...) {
        return false;
    }
}

bool PromptLetter(HWND hwnd, const std::string& prompt, char& outChar) {
    std::string raw;
    if (!PromptText(hwnd, "Letter Move", prompt, false, 2, raw) || raw.empty()) return false;
    char c = static_cast<char>(std::toupper(static_cast<unsigned char>(raw[0])));
    if (c < 'A' || c > 'Z') return false;
    outChar = c;
    return true;
}

bool IsPyramidCell(int r, int c) {
    return (r == 0 && c == 2) ||
           (r == 1 && c >= 1 && c <= 3) ||
           (r == 2 && c >= 0 && c <= 4);
}

bool IsDiamondCell(int r, int c) {
    if (r < 0 || r >= 5 || c < 0 || c >= 5) return false;
    int dr = (r >= 2) ? (r - 2) : (2 - r);
    int dc = (c >= 2) ? (c - 2) : (2 - c);
    return (dr + dc) <= 2;
}

void UpdateScreen(HWND hwnd) {
    bool isOver = false;
    std::string statusMsg;

    if (g_currentGame == GameId::NUMERICAL_XO) {
        if (!g_game_num) return;
        const auto matrix = g_game_num->get_board().get_display_matrix();
        isOver = (g_game_num->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                if (r < 3 && c < 3) {
                    int val = matrix[r][c];
                    std::string text = (val == 0) ? " " : std::to_string(val);
                    SetWindowTextA(g_cells[r][c], text.c_str());
                    ShowWindow(g_cells[r][c], SW_SHOW);
                    EnableWindow(g_cells[r][c], !isOver);
                } else {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        if (isOver) {
            statusMsg = g_game_num->get_status_message();
        } else {
            bool oddTurn = (g_game_num->get_board().get_n_moves() % 2 == 0);
            statusMsg = "Turn: " + g_game_num->get_current_player().get_name()
                      + (oddTurn ? " (Odd 1-9)" : " (Even 2-8)");
        }
    } else {
        if (!g_game_char) return;
        const auto matrix = g_game_char->get_board().get_display_matrix();
        isOver = (g_game_char->get_status() != bgf::GameStatus::IN_PROGRESS);

        int activeRows = 3;
        int activeCols = 3;
        if (g_currentGame == GameId::FOUR_IN_A_ROW) {
            activeRows = 6; activeCols = 7;
        } else if (g_currentGame == GameId::FOUR_BY_FOUR_XO) {
            activeRows = 4; activeCols = 4;
        } else if (g_currentGame == GameId::XO_5X5 || g_currentGame == GameId::DIAMOND_XO) {
            activeRows = 5; activeCols = 5;
        } else if (g_currentGame == GameId::PYRAMID_XO) {
            activeRows = 3; activeCols = 5;
        }

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                bool visible = (r < activeRows && c < activeCols);
                if (g_currentGame == GameId::PYRAMID_XO) {
                    visible = IsPyramidCell(r, c);
                }

                if (visible) {
                    char ch = matrix[r][c];
                    if (g_currentGame == GameId::MEMORY_XO && ch != ' ' && ch != '.') {
                        ch = '?';
                    } else if (ch == '.') {
                        ch = ' ';
                    }

                    char label[2] = { ch, '\0' };
                    SetWindowTextA(g_cells[r][c], label);
                    ShowWindow(g_cells[r][c], SW_SHOW);

                    bool cellEnabled = !isOver;
                    if (g_currentGame == GameId::DIAMOND_XO && !IsDiamondCell(r, c)) {
                        cellEnabled = false;
                        SetWindowTextA(g_cells[r][c], "#");
                    }
                    EnableWindow(g_cells[r][c], cellEnabled);
                } else {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        if (isOver) {
            statusMsg = g_game_char->get_status_message();
            if (g_currentGame == GameId::SUS_XO) {
                if (const auto* sb = dynamic_cast<const SUSBoard*>(&g_game_char->get_board())) {
                    statusMsg += " [P1: " + std::to_string(sb->get_score_p1())
                               + " | P2: " + std::to_string(sb->get_score_p2()) + "]";
                }
            }
        } else {
            const auto& curP = g_game_char->get_current_player();
            statusMsg = "Turn: " + curP.get_name();
            if (g_currentGame != GameId::WORD_XO) {
                statusMsg += " (" + std::string(1, curP.get_symbol()) + ")";
            }

            if (g_currentGame == GameId::FOUR_BY_FOUR_XO) {
                if (g_selRow != -1) {
                    statusMsg += " [Selected (" + std::to_string(g_selRow) + "," + std::to_string(g_selCol) + ")]";
                } else {
                    statusMsg += " (Click piece, then neighbor)";
                }
            } else if (g_currentGame == GameId::SUS_XO) {
                if (const auto* sb = dynamic_cast<const SUSBoard*>(&g_game_char->get_board())) {
                    statusMsg += " [P1: " + std::to_string(sb->get_score_p1())
                               + " | P2: " + std::to_string(sb->get_score_p2()) + "]";
                }
            } else if (g_currentGame == GameId::FOUR_IN_A_ROW) {
                statusMsg += " (Click column 0-6)";
            } else if (g_currentGame == GameId::WORD_XO) {
                statusMsg += " (Click cell & enter A-Z)";
            }
        }
    }

    SetWindowTextA(g_statusText, statusMsg.c_str());
    if (isOver) {
        g_selRow = -1;
        g_selCol = -1;
        MessageBoxA(hwnd, statusMsg.c_str(), "Game Over", MB_OK);
    }
}

void StartSelectedGame(HWND hwnd) {
    g_selRow = -1;
    g_selCol = -1;

    SetWindowTextA(g_btnModeA, (g_currentGame == GameId::NUMERICAL_XO) ? "vs Random" : "Human vs AI");
    SetWindowTextA(g_btnModeB, "2 Players");

    if (g_currentGame == GameId::NUMERICAL_XO) {
        g_game_char.reset();
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN);
        auto p2 = g_vsSecondMode
            ? std::make_shared<bgf::RandomPlayer<int>>("Random Bot", 2)
            : std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN);

        g_game_num = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
        UpdateScreen(hwnd);
        return;
    }

    g_game_num.reset();
    std::shared_ptr<bgf::Board<char>> board;
    std::shared_ptr<bgf::Player<char>> p1;
    std::shared_ptr<bgf::Player<char>> p2;

    switch (g_currentGame) {
    case GameId::INFINITY_XO:
        board = std::make_shared<InfinityBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<InfinityMinimaxPlayer>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::FOUR_BY_FOUR_XO:
        board = std::make_shared<FourByFourBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<FourByFourSmartAI>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::PYRAMID_XO:
        board = std::make_shared<PyramidBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<PyramidSmartAI>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::SUS_XO: {
        int ans = MessageBoxA(hwnd,
            "Choose fixed letter for Player 1:\nYes = 'S' (Player 2 gets 'U')\nNo  = 'U' (Player 2 gets 'S')",
            "SUS Letter Choice", MB_YESNO | MB_ICONQUESTION);
        g_susSymP1 = (ans == IDNO) ? 'U' : 'S';
        g_susSymP2 = (g_susSymP1 == 'S') ? 'U' : 'S';

        board = std::make_shared<SUSBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player 1", g_susSymP1, bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<SUSMinimaxPlayer>("Smart AI", g_susSymP2, g_susSymP1, 6)
            : std::make_shared<bgf::Player<char>>("Player 2", g_susSymP2, bgf::PlayerType::HUMAN);
        break;
    }

    case GameId::FOUR_IN_A_ROW:
        board = std::make_shared<FourInARowBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player 1", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<FourInARowMinimaxPlayer>("Smart AI", 'O', 5)
            : std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::WORD_XO:
        board = std::make_shared<WordXOBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player 1", '1', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<WordXOMinimaxPlayer>("Smart AI", '2')
            : std::make_shared<bgf::Player<char>>("Player 2", '2', bgf::PlayerType::HUMAN);
        break;

    case GameId::MEMORY_XO:
        board = std::make_shared<MemoryXOBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<MemoryXOMinimaxPlayer>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::XO_5X5:
        board = std::make_shared<XO5x5Board>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<XO5x5MinimaxPlayer>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::MISERE_XO:
        board = std::make_shared<MisereBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<MisereAIPlayer>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::DIAMOND_XO:
        board = std::make_shared<DiamondBoard>();
        p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        p2 = g_vsSecondMode
            ? std::make_shared<DiamondAIPlayer>("Smart AI", 'O')
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;

    case GameId::NUMERICAL_XO:
        break;
    }

    g_game_char = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_uiFont = CreateFontA(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_gameCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            20, 14, 330, 260, hwnd, (HMENU)(INT_PTR)IDC_GAME_COMBO, nullptr, nullptr);
        SendMessageA(g_gameCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        for (const auto& g : kGames) {
            SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)g.title);
        }
        SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);

        g_btnModeA = CreateWindowA("BUTTON", "Human vs AI", WS_VISIBLE | WS_CHILD,
            360, 14, 110, 28, hwnd, (HMENU)(INT_PTR)IDC_BTN_MODE_A, nullptr, nullptr);
        g_btnModeB = CreateWindowA("BUTTON", "2 Players", WS_VISIBLE | WS_CHILD,
            476, 14, 110, 28, hwnd, (HMENU)(INT_PTR)IDC_BTN_MODE_B, nullptr, nullptr);

        SendMessageA(g_btnModeA, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_btnModeB, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 50, 566, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_bigFont = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                int id = IDC_CELL_BASE + (r * 7 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 82, 82 + r * 68, 76, 62,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartSelectedGame(hwnd);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_GAME_COMBO && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < static_cast<LRESULT>(kGames.size())) {
                g_currentGame = kGames[static_cast<size_t>(sel)].id;
                StartSelectedGame(hwnd);
            }
            return 0;
        }

        if (id == IDC_BTN_MODE_A) {
            g_vsSecondMode = true;
            StartSelectedGame(hwnd);
            return 0;
        }

        if (id == IDC_BTN_MODE_B) {
            g_vsSecondMode = false;
            StartSelectedGame(hwnd);
            return 0;
        }

        if (id >= IDC_CELL_BASE && id < IDC_CELL_BASE + 42) {
            int idx = id - IDC_CELL_BASE;
            int row = idx / 7;
            int col = idx % 7;

            if (g_currentGame == GameId::NUMERICAL_XO) {
                if (!g_game_num) return 0;
                bool oddTurn = (g_game_num->get_board().get_n_moves() % 2 == 0);
                std::string hint = oddTurn
                    ? "Enter ODD (1, 3, 5, 7, 9):"
                    : "Enter EVEN (2, 4, 6, 8):";
                int num = 0;
                if (PromptNumber(hwnd, hint, num)) {
                    if (g_game_num->submit_move(bgf::Move<int>(row, col, num))) {
                        if (g_game_num->get_status() == bgf::GameStatus::IN_PROGRESS &&
                            g_game_num->get_current_player().get_type() == bgf::PlayerType::RANDOM) {
                            g_game_num->step_ai();
                        }
                        UpdateScreen(hwnd);
                    } else {
                        MessageBoxA(hwnd, "Invalid move or number!", "Invalid", MB_ICONWARNING);
                    }
                }
                return 0;
            }

            if (!g_game_char) return 0;

            if (g_currentGame == GameId::FOUR_BY_FOUR_XO) {
                char sym = g_game_char->get_current_player().get_symbol();
                const auto matrix = g_game_char->get_board().get_display_matrix();

                if (matrix[row][col] == sym) {
                    g_selRow = row;
                    g_selCol = col;
                    UpdateScreen(hwnd);
                } else if (g_selRow != -1) {
                    if (g_game_char->submit_move(bgf::Move<char>(row, col, sym, g_selRow, g_selCol))) {
                        g_selRow = -1;
                        g_selCol = -1;
                        g_game_char->step_ai();
                        UpdateScreen(hwnd);
                    } else {
                        MessageBoxA(hwnd, "Move must be 1 step orthogonally to an empty cell!", "Invalid Move", MB_ICONWARNING);
                    }
                }
                return 0;
            }

            if (g_currentGame == GameId::FOUR_IN_A_ROW) {
                char sym = g_game_char->get_current_player().get_symbol();
                if (g_game_char->submit_move(bgf::Move<char>(0, col, sym))) {
                    g_game_char->step_ai();
                    UpdateScreen(hwnd);
                } else {
                    MessageBoxA(hwnd, "Column is full or invalid!", "Invalid Move", MB_ICONWARNING);
                }
                return 0;
            }

            if (g_currentGame == GameId::WORD_XO) {
                char letter = 'A';
                if (PromptLetter(hwnd, "Enter uppercase letter (A-Z):", letter)) {
                    if (g_game_char->submit_move(bgf::Move<char>(row, col, letter))) {
                        g_game_char->step_ai();
                        UpdateScreen(hwnd);
                    } else {
                        MessageBoxA(hwnd, "Invalid cell or letter!", "Invalid Move", MB_ICONWARNING);
                    }
                }
                return 0;
            }

            char sym = g_game_char->get_current_player().get_symbol();
            if (g_game_char->submit_move(bgf::Move<char>(row, col, sym))) {
                g_game_char->step_ai();
                UpdateScreen(hwnd);
            } else {
                MessageBoxA(hwnd, "Invalid move!", "Invalid Move", MB_ICONWARNING);
            }
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        if (g_bigFont) DeleteObject(g_bigFont);
        if (g_uiFont) DeleteObject(g_uiFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAI_11_Games_Window";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FCAI_11_Games_Window", "FCAI Board Games Suite (11 Games)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 620, 560,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
