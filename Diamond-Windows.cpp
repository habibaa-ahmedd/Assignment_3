#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>
#include <cmath>

#include "BoardGame_Framework.h"
#include "Diamond.h"

// ==================== Global Variables ====================

HWND g_cells[5][5] = {};
HWND g_statusText = nullptr;

HFONT g_bigFont = nullptr;
HFONT g_buttonFont = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_game;

// ==================== Update Screen ====================

void UpdateScreen(HWND hwnd) {
    if (!g_game) return;

    const auto board = g_game->get_board().get_display_matrix();

    bool isOver =
        (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {

            if (std::abs(r - 2) + std::abs(c - 2) > 2)
                continue;

            char label[2] = { board[r][c], '\0' };

            SetWindowTextA(g_cells[r][c], label);

            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();

        SetWindowTextA(g_statusText, msg.c_str());

        MessageBoxA(hwnd, msg.c_str(),
            "Diamond XO - Game Over", MB_OK);
    }
    else {
        std::string turn =
            "Turn: " + g_game->get_current_player().get_name();

        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// ==================== Start New Game ====================

void StartGame(HWND hwnd, bool vsAI) {

    auto board = std::make_shared<DiamondXOBoard>();

    auto p1 = std::make_shared<bgf::Player<char>>(
        "Player X", 'X', bgf::PlayerType::HUMAN
    );

    std::shared_ptr<bgf::Player<char>> p2;

    if (vsAI) {
        p2 = std::make_shared<DiamondXOPlayer>(
            "Smart AI", 'O'
        );
    }
    else {
        p2 = std::make_shared<bgf::Player<char>>(
            "Player O", 'O', bgf::PlayerType::HUMAN
        );
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
        p1, p2
    };

    g_game = std::make_unique<bgf::GameEngine<char>>(
        board, players, nullptr
    );

    UpdateScreen(hwnd);
}

// ==================== Window Procedure ====================

LRESULT CALLBACK WindowProc(
    HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam
) {

    if (msg == WM_CREATE) {

        HWND btnAI = CreateWindowA(
            "BUTTON", "Human vs AI",
            WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35,
            hwnd, (HMENU)(INT_PTR)1,
            nullptr, nullptr
        );

        HWND btnHuman = CreateWindowA(
            "BUTTON", "2 Players",
            WS_VISIBLE | WS_CHILD,
            190, 15, 150, 35,
            hwnd, (HMENU)(INT_PTR)2,
            nullptr, nullptr
        );

        g_statusText = CreateWindowA(
            "STATIC", "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 340, 30,
            hwnd, nullptr, nullptr, nullptr
        );

        g_bigFont = CreateFontA(
            38, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );

        g_buttonFont = CreateFontA(
            16, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );

        SendMessageA(btnAI, WM_SETFONT,
            (WPARAM)g_buttonFont, TRUE);

        SendMessageA(btnHuman, WM_SETFONT,
            (WPARAM)g_buttonFont, TRUE);

        SendMessageA(g_statusText, WM_SETFONT,
            (WPARAM)g_buttonFont, TRUE);

        const int cellSize = 64;
        const int startX = 20;
        const int startY = 110;
        const int gap = 68;

        for (int r = 0; r < 5; ++r) {

            for (int c = 0; c < 5; ++c) {

                if (std::abs(r - 2) + std::abs(c - 2) > 2)
                    continue;

                int id = 100 + r * 5 + c;

                g_cells[r][c] = CreateWindowA(
                    "BUTTON", " ",
                    WS_VISIBLE | WS_CHILD,
                    startX + c * gap,
                    startY + r * gap,
                    cellSize, cellSize,
                    hwnd,
                    (HMENU)(INT_PTR)id,
                    nullptr, nullptr
                );

                SendMessageA(
                    g_cells[r][c],
                    WM_SETFONT,
                    (WPARAM)g_bigFont,
                    TRUE
                );
            }
        }

        StartGame(hwnd, true);

        return 0;
    }

    // ==================== Button Clicks ====================

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);

        if (id == 1) {
            StartGame(hwnd, true);
            return 0;
        }

        if (id == 2) {
            StartGame(hwnd, false);
            return 0;
        }

        if (id >= 100 && id <= 124) {

            if (!g_game) return 0;

            int row = (id - 100) / 5;
            int col = (id - 100) % 5;

            if (std::abs(row - 2) + std::abs(col - 2) > 2)
                return 0;

            char sym =
                g_game->get_current_player().get_symbol();

            if (g_game->submit_move(
                bgf::Move<char>(row, col, sym)
            )) {

                g_game->step_ai();

                UpdateScreen(hwnd);
            }

            return 0;
        }
    }

    // ==================== Destroy Window ====================

    if (msg == WM_DESTROY) {

        g_game.reset();

        if (g_bigFont)
            DeleteObject(g_bigFont);

        if (g_buttonFont)
            DeleteObject(g_buttonFont);

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ==================== WinMain ====================

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int nCmdShow
) {

    WNDCLASSA wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "DiamondXOWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "DiamondXOWindow",
        "Diamond XO Game",
        WS_OVERLAPPEDWINDOW &
        ~WS_THICKFRAME &
        ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        405,
        535,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;

    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}