#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>

// Unchanged framework and game files
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "InfinityXO_Game.h"

// UI Handles
HWND g_cells[3][3];
HWND g_statusText;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

bool g_isInfinity = false;

// Update all 9 buttons and the status label from the framework's board
void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            // Keep cells enabled so Windows draws X and O in solid black instead of gray
            // (Your framework's submit_move() already ignores clicks on occupied cells)
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name();
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// Start a new game (vsAI = true for Human vs Minimax, false for 2 Humans)
void StartGame(HWND hwnd, bool vsAI, bool isInfinity) {
    g_isInfinity = isInfinity;

    std::shared_ptr<bgf::Board<char>> board;
    std::shared_ptr<bgf::Player<char>> p1 =
        std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;

    if (isInfinity) {
        board = std::make_shared<InfinityBoard>();
        if (vsAI) {
            p2 = std::make_shared<InfinityMinimaxPlayer>("Smart AI", 'O');
        }
        else {
            p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        }
    }
    else {
        board = std::make_shared<XOBoard>();
        if (vsAI) {
            p2 = std::make_shared<XOMinimaxPlayer>("Smart AI", 'O');
        }
        else {
            p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        }
    }

    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

// Handles all window events (creation, button clicks, closing)
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        // Mode buttons (ID 1 = vs AI, ID 2 = vs Human)
        CreateWindowA("BUTTON", "XO: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "XO: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)2, nullptr, nullptr);
        CreateWindowA("BUTTON", "InfXO: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 54, 150, 35, hwnd, (HMENU)3, nullptr, nullptr);
        CreateWindowA("BUTTON", "InfXO: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 54, 150, 35, hwnd, (HMENU)4, nullptr, nullptr);

        g_statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 98, 310, 25, hwnd, nullptr, nullptr, nullptr);

        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = 100 + (r * 3 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 132 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd, true, false); // Start normal Human vs AI by default
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) StartGame(hwnd, true, false);
        if (id == 2) StartGame(hwnd, false, false);
        if (id == 3) StartGame(hwnd, true, true);
        if (id == 4) StartGame(hwnd, false, true);

        // Clicked one of the 9 board buttons
        if (id >= 100 && id <= 108) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;
            char sym = g_game->get_current_player().get_symbol();

            // 1. Apply human move using existing framework
            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                // 2. If next player is AI, let the framework run its turn automatically
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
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

    HWND hwnd = CreateWindowA("XOWindow", "X-O Game",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 505,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}