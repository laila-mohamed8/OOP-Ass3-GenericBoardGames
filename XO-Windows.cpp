#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <memory>
#include <string>

// Framework and all game headers
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "InfinityXO_Game.h"
#include "NumericalBoard_update.h"
#include "FourByFourBoard.h"
#include "PyramidBoard.H"
#include "SUS_Game.h"
#include "FourInARow_Game.h"

enum class GameMode {
    XO_AI,
    XO_2P,
    INFINITY_AI,
    INFINITY_2P,
    NUMERICAL_2P,
    NUMERICAL_RANDOM,
    FOUR_AI,
    FOUR_2P,
    PYRAMID_AI,
    PYRAMID_2P,
    SUS_AI,
    SUS_2P,
    CONNECT4_AI,
    CONNECT4_2P
};

HWND g_cells[6][7];
HWND g_statusText;
HFONT g_bigFont;

GameMode g_mode = GameMode::XO_AI;
std::unique_ptr<bgf::GameEngine<char>> g_game_char;
std::unique_ptr<bgf::GameEngine<int>> g_game_num;

char g_susSymP1 = 'S';
char g_susSymP2 = 'U';

int g_selRow = -1;
int g_selCol = -1;

struct NumInputData {
    std::string prompt;
    int value = 0;
    bool ok = false;
};

INT_PTR CALLBACK NumPromptDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INITDIALOG: {
        SetWindowLongPtrA(hDlg, GWLP_USERDATA, lParam);
        auto* data = reinterpret_cast<NumInputData*>(lParam);
        SetWindowTextA(hDlg, "Numerical Move");
        if (HWND lbl = GetDlgItem(hDlg, 1001)) {
            SetWindowTextA(lbl, data->prompt.c_str());
        }
        return TRUE;
    }
    case WM_COMMAND: {
        auto* data = reinterpret_cast<NumInputData*>(GetWindowLongPtrA(hDlg, GWLP_USERDATA));
        int id = LOWORD(wParam);
        if (id == IDOK) {
            char buf[32] = {};
            GetDlgItemTextA(hDlg, 1002, buf, sizeof(buf));
            try {
                data->value = std::stoi(buf);
                data->ok = true;
            } catch (...) {
                data->ok = false;
            }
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

bool PromptNumber(HWND hwnd, const std::string& prompt, int& outNum) {
    alignas(4) unsigned char dlgBuf[512] = {};
    auto* hdr = reinterpret_cast<DLGTEMPLATE*>(dlgBuf);
    hdr->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    hdr->cdit = 4;
    hdr->cx = 165;
    hdr->cy = 75;

    unsigned char* ptr = dlgBuf + sizeof(DLGTEMPLATE);
    *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
    *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
    int titleLen = MultiByteToWideChar(CP_ACP, 0, "Numerical Move", -1,
        reinterpret_cast<LPWSTR>(ptr), 32);
    ptr += titleLen * sizeof(wchar_t);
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

        int tLen = MultiByteToWideChar(CP_ACP, 0, text, -1,
            reinterpret_cast<LPWSTR>(ptr), 128);
        ptr += tLen * sizeof(wchar_t);

        *reinterpret_cast<WORD*>(ptr) = 0; ptr += 2;
        ptr = reinterpret_cast<unsigned char*>((reinterpret_cast<uintptr_t>(ptr) + 3) & ~3);
    };

    addItem(1001, "STATIC", prompt.c_str(), 10, 10, 145, 14, SS_LEFT);
    addItem(1002, "EDIT", "", 10, 28, 145, 14, WS_BORDER | WS_TABSTOP | ES_NUMBER);
    addItem(IDOK, "BUTTON", "OK", 34, 50, 45, 16, BS_DEFPUSHBUTTON | WS_TABSTOP);
    addItem(IDCANCEL, "BUTTON", "Cancel", 86, 50, 45, 16, BS_PUSHBUTTON | WS_TABSTOP);

    NumInputData data{ prompt, 0, false };
    DialogBoxIndirectParamA(GetModuleHandleA(nullptr), hdr, hwnd,
        NumPromptDlgProc, reinterpret_cast<LPARAM>(&data));

    if (!data.ok) return false;
    outNum = data.value;
    return true;
}

bool IsPyramidCell(int r, int c) {
    return (r == 0 && c == 2) ||
           (r == 1 && c >= 1 && c <= 3) ||
           (r == 2 && c >= 0 && c <= 4);
}

void UpdateScreen(HWND hwnd) {
    bool isOver = false;
    std::string statusMsg;

    bool isNumMode = (g_mode == GameMode::NUMERICAL_2P || g_mode == GameMode::NUMERICAL_RANDOM);
    bool isFourMode = (g_mode == GameMode::FOUR_AI || g_mode == GameMode::FOUR_2P);
    bool isPyramidMode = (g_mode == GameMode::PYRAMID_AI || g_mode == GameMode::PYRAMID_2P);
    bool isSusMode = (g_mode == GameMode::SUS_AI || g_mode == GameMode::SUS_2P);
    bool isConnect4Mode = (g_mode == GameMode::CONNECT4_AI || g_mode == GameMode::CONNECT4_2P);

    if (isNumMode) {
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
            std::string parity = oddTurn ? "Odd 1-9" : "Even 2-8";
            statusMsg = "Turn: " + g_game_num->get_current_player().get_name() + " (" + parity + ")";
        }
    } else {
        if (!g_game_char) return;
        const auto matrix = g_game_char->get_board().get_display_matrix();
        isOver = (g_game_char->get_status() != bgf::GameStatus::IN_PROGRESS);

        int activeRows = isConnect4Mode ? 6 : (isFourMode ? 4 : 3);
        int activeCols = isConnect4Mode ? 7 : (isFourMode ? 4 : (isPyramidMode ? 5 : 3));

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                bool visible = (r < activeRows && c < activeCols);
                if (isPyramidMode) {
                    visible = IsPyramidCell(r, c);
                }

                if (visible) {
                    char ch = matrix[r][c];
                    if (ch == '.') ch = ' ';
                    char label[2] = { ch, '\0' };
                    SetWindowTextA(g_cells[r][c], label);
                    ShowWindow(g_cells[r][c], SW_SHOW);
                    EnableWindow(g_cells[r][c], !isOver);
                } else {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        if (isOver) {
            statusMsg = g_game_char->get_status_message();
            if (isSusMode) {
                if (const auto* sb = dynamic_cast<const SUSBoard*>(&g_game_char->get_board())) {
                    statusMsg += " [P1: " + std::to_string(sb->get_score_p1())
                               + " | P2: " + std::to_string(sb->get_score_p2()) + "]";
                }
            }
        } else {
            statusMsg = "Turn: " + g_game_char->get_current_player().get_name()
                        + " (" + std::string(1, g_game_char->get_current_player().get_symbol()) + ")";
            if (isFourMode) {
                if (g_selRow != -1) {
                    statusMsg += " [Selected (" + std::to_string(g_selRow) + "," + std::to_string(g_selCol) + ")]";
                } else {
                    statusMsg += " (Click piece, then neighbor)";
                }
            } else if (isSusMode) {
                if (const auto* sb = dynamic_cast<const SUSBoard*>(&g_game_char->get_board())) {
                    statusMsg += " [P1: " + std::to_string(sb->get_score_p1())
                               + " | P2: " + std::to_string(sb->get_score_p2()) + "]";
                }
            } else if (isConnect4Mode) {
                statusMsg += " (Click column 0-6)";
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

void StartGame(HWND hwnd, GameMode mode) {
    g_mode = mode;
    g_selRow = -1;
    g_selCol = -1;

    if (mode == GameMode::NUMERICAL_2P || mode == GameMode::NUMERICAL_RANDOM) {
        g_game_char.reset();
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN);
        auto p2 = (mode == GameMode::NUMERICAL_RANDOM)
            ? std::make_shared<bgf::RandomPlayer<int>>("Random Bot", 2)
            : std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN);

        g_game_num = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
    } else {
        g_game_num.reset();
        std::shared_ptr<bgf::Board<char>> board;
        std::shared_ptr<bgf::Player<char>> p1;
        std::shared_ptr<bgf::Player<char>> p2;

        if (mode == GameMode::SUS_2P || mode == GameMode::SUS_AI) {
            int ans = MessageBoxA(hwnd,
                "Choose fixed letter for Player 1:\nYes = 'S' (Player 2 gets 'U')\nNo  = 'U' (Player 2 gets 'S')",
                "SUS Letter Choice", MB_YESNO | MB_ICONQUESTION);
            g_susSymP1 = (ans == IDNO) ? 'U' : 'S';
            g_susSymP2 = (g_susSymP1 == 'S') ? 'U' : 'S';

            board = std::make_shared<SUSBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player 1", g_susSymP1, bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::SUS_AI)
                ? std::make_shared<SUSMinimaxPlayer>("Smart AI", g_susSymP2, g_susSymP1, 6)
                : std::make_shared<bgf::Player<char>>("Player 2", g_susSymP2, bgf::PlayerType::HUMAN);
        } else if (mode == GameMode::CONNECT4_2P || mode == GameMode::CONNECT4_AI) {
            board = std::make_shared<FourInARowBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player 1", 'X', bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::CONNECT4_AI)
                ? std::make_shared<FourInARowMinimaxPlayer>("Smart AI", 'O', 5)
                : std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        } else if (mode == GameMode::INFINITY_2P || mode == GameMode::INFINITY_AI) {
            board = std::make_shared<InfinityBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::INFINITY_AI)
                ? std::make_shared<InfinityMinimaxPlayer>("Smart AI", 'O')
                : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        } else if (mode == GameMode::FOUR_2P || mode == GameMode::FOUR_AI) {
            board = std::make_shared<FourByFourBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::FOUR_AI)
                ? std::make_shared<FourByFourSmartAI>("Smart AI", 'O')
                : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        } else if (mode == GameMode::PYRAMID_2P || mode == GameMode::PYRAMID_AI) {
            board = std::make_shared<PyramidBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::PYRAMID_AI)
                ? std::make_shared<PyramidSmartAI>("Smart AI", 'O')
                : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        } else {
            board = std::make_shared<XOBoard>();
            p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
            p2 = (mode == GameMode::XO_AI)
                ? std::make_shared<XOMinimaxPlayer>("Smart AI", 'O')
                : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        }

        g_game_char = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    }

    UpdateScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        CreateWindowA("BUTTON", "XO: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 10, 280, 26, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "XO: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 10, 280, 26, hwnd, (HMENU)2, nullptr, nullptr);

        CreateWindowA("BUTTON", "InfXO: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 40, 280, 26, hwnd, (HMENU)3, nullptr, nullptr);
        CreateWindowA("BUTTON", "InfXO: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 40, 280, 26, hwnd, (HMENU)4, nullptr, nullptr);

        CreateWindowA("BUTTON", "Num: 2 Players", WS_VISIBLE | WS_CHILD,
            20, 70, 280, 26, hwnd, (HMENU)5, nullptr, nullptr);
        CreateWindowA("BUTTON", "Num: vs Random", WS_VISIBLE | WS_CHILD,
            310, 70, 280, 26, hwnd, (HMENU)6, nullptr, nullptr);

        CreateWindowA("BUTTON", "4x4: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 100, 280, 26, hwnd, (HMENU)7, nullptr, nullptr);
        CreateWindowA("BUTTON", "4x4: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 100, 280, 26, hwnd, (HMENU)8, nullptr, nullptr);

        CreateWindowA("BUTTON", "Pyramid: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 130, 280, 26, hwnd, (HMENU)9, nullptr, nullptr);
        CreateWindowA("BUTTON", "Pyramid: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 130, 280, 26, hwnd, (HMENU)10, nullptr, nullptr);

        CreateWindowA("BUTTON", "SUS: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 160, 280, 26, hwnd, (HMENU)11, nullptr, nullptr);
        CreateWindowA("BUTTON", "SUS: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 160, 280, 26, hwnd, (HMENU)12, nullptr, nullptr);

        CreateWindowA("BUTTON", "Connect4: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 190, 280, 26, hwnd, (HMENU)13, nullptr, nullptr);
        CreateWindowA("BUTTON", "Connect4: 2 Players", WS_VISIBLE | WS_CHILD,
            310, 190, 280, 26, hwnd, (HMENU)14, nullptr, nullptr);

        g_statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 224, 570, 24, hwnd, nullptr, nullptr, nullptr);

        g_bigFont = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                int id = 100 + (r * 7 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 82, 254 + r * 68, 76, 62,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd, GameMode::XO_AI);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) StartGame(hwnd, GameMode::XO_AI);
        if (id == 2) StartGame(hwnd, GameMode::XO_2P);
        if (id == 3) StartGame(hwnd, GameMode::INFINITY_AI);
        if (id == 4) StartGame(hwnd, GameMode::INFINITY_2P);
        if (id == 5) StartGame(hwnd, GameMode::NUMERICAL_2P);
        if (id == 6) StartGame(hwnd, GameMode::NUMERICAL_RANDOM);
        if (id == 7) StartGame(hwnd, GameMode::FOUR_AI);
        if (id == 8) StartGame(hwnd, GameMode::FOUR_2P);
        if (id == 9) StartGame(hwnd, GameMode::PYRAMID_AI);
        if (id == 10) StartGame(hwnd, GameMode::PYRAMID_2P);
        if (id == 11) StartGame(hwnd, GameMode::SUS_AI);
        if (id == 12) StartGame(hwnd, GameMode::SUS_2P);
        if (id == 13) StartGame(hwnd, GameMode::CONNECT4_AI);
        if (id == 14) StartGame(hwnd, GameMode::CONNECT4_2P);

        if (id >= 100 && id < 142) {
            int idx = id - 100;
            int row = idx / 7;
            int col = idx % 7;

            bool isNumMode = (g_mode == GameMode::NUMERICAL_2P || g_mode == GameMode::NUMERICAL_RANDOM);
            bool isFourMode = (g_mode == GameMode::FOUR_AI || g_mode == GameMode::FOUR_2P);
            bool isConnect4Mode = (g_mode == GameMode::CONNECT4_AI || g_mode == GameMode::CONNECT4_2P);

            if (isNumMode) {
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
                            if (!g_game_num->step_ai()) {
                                g_game_num->submit_move(bgf::Move<int>(0, 0, -1));
                            }
                        }
                        UpdateScreen(hwnd);
                    } else {
                        MessageBoxA(hwnd, "Invalid move or number!", "Invalid", MB_ICONWARNING);
                    }
                }
            } else if (isFourMode) {
                if (!g_game_char) return 0;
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
            } else if (isConnect4Mode) {
                if (!g_game_char) return 0;
                char sym = g_game_char->get_current_player().get_symbol();
                if (g_game_char->submit_move(bgf::Move<char>(0, col, sym))) {
                    g_game_char->step_ai();
                    UpdateScreen(hwnd);
                } else {
                    MessageBoxA(hwnd, "Column is full or invalid!", "Invalid Move", MB_ICONWARNING);
                }
            } else {
                if (!g_game_char) return 0;
                char sym = g_game_char->get_current_player().get_symbol();
                if (g_game_char->submit_move(bgf::Move<char>(row, col, sym))) {
                    g_game_char->step_ai();
                    UpdateScreen(hwnd);
                }
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        if (g_bigFont) DeleteObject(g_bigFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "XOWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("XOWindow", "Board Game Suite",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 620, 730,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
