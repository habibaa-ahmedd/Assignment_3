#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Pyramid.h"

// ==================== Global Variables ====================

HWND g_cells[3][5];
HWND g_statusText;

HFONT g_bigFont = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_game;

// ==================== Update Screen ====================

void UpdateScreen(HWND hwnd) {

    const auto board = g_game->get_board().get_display_matrix();

    bool isOver =
        (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {

        for (int c = 0; c < 5; ++c) {

            // Hide cells outside the pyramid
            if (c < 2 - r || c > 2 + r) {
                ShowWindow(g_cells[r][c], SW_HIDE);
                continue;
            }

            ShowWindow(g_cells[r][c], SW_SHOW);

            char label[2] = { board[r][c], '\0' };

            SetWindowTextA(g_cells[r][c], label);

            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {

        std::string msg = g_game->get_status_message();

        SetWindowTextA(g_statusText, msg.c_str());

        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);

    }
    else {

        std::string turn =
            "Turn: " + g_game->get_current_player().get_name();

        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// ==================== Start Game ====================

void StartGame(HWND hwnd, bool vsAI) {

    auto board = std::make_shared<PyramidXOBoard>();

    auto p1 = std::make_shared<bgf::Player<char>>(
        "Player X",
        'X',
        bgf::PlayerType::HUMAN
    );

    std::shared_ptr<bgf::Player<char>> p2;

    if (vsAI) {

        p2 = std::make_shared<PyramidXOPlayer>(
            "Smart AI",
            'O'
        );

    }
    else {

        p2 = std::make_shared<bgf::Player<char>>(
            "Player O",
            'O',
            bgf::PlayerType::HUMAN
        );
    }

    g_game = std::make_unique<bgf::GameEngine<char>>(
        board,
        std::array{ p1, p2 },
        nullptr
    );

    UpdateScreen(hwnd);
}

// ==================== Window Procedure ====================

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {

    if (msg == WM_CREATE) {

        // Mode buttons

        CreateWindowA(
            "BUTTON",
            "New: Human vs AI",
            WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35,
            hwnd,
            (HMENU)(INT_PTR)1,
            nullptr,
            nullptr
        );

        CreateWindowA(
            "BUTTON",
            "New: 2 Players",
            WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35,
            hwnd,
            (HMENU)(INT_PTR)2,
            nullptr,
            nullptr
        );

        // Status label

        g_statusText = CreateWindowA(
            "STATIC",
            "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 360, 30,
            hwnd,
            nullptr,
            nullptr,
            nullptr
        );

        // Font for X and O

        g_bigFont = CreateFontA(
            42, 0, 0, 0,
            FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );

        // Create pyramid cells: 3 rows x 5 columns

        for (int r = 0; r < 3; ++r) {

            for (int c = 0; c < 5; ++c) {

                int id = 100 + (r * 5 + c);

                g_cells[r][c] = CreateWindowA(
                    "BUTTON",
                    " ",
                    WS_VISIBLE | WS_CHILD,
                    0, 0, 70, 70,
                    hwnd,
                    (HMENU)(INT_PTR)id,
                    nullptr,
                    nullptr
                );

                SendMessageA(
                    g_cells[r][c],
                    WM_SETFONT,
                    (WPARAM)g_bigFont,
                    TRUE
                );

                // Position cells to form a pyramid

                int x = 40 + c * 75;
                int y = 115 + r * 75;

                SetWindowPos(
                    g_cells[r][c],
                    nullptr,
                    x,
                    y,
                    70,
                    70,
                    SWP_NOZORDER
                );

                // Hide invalid pyramid positions

                if (c < 2 - r || c > 2 + r) {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        StartGame(hwnd, true);

        return 0;
    }

    // ==================== Button Clicks ====================

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);

        // Start Human vs AI

        if (id == 1) {
            StartGame(hwnd, true);
            return 0;
        }

        // Start Human vs Human

        if (id == 2) {
            StartGame(hwnd, false);
            return 0;
        }

        // Board cell clicked

        if (id >= 100 && id <= 114) {

            int index = id - 100;

            int row = index / 5;
            int col = index % 5;

            // Ignore positions outside pyramid

            if (col < 2 - row || col > 2 + row) {
                return 0;
            }

            char sym =
                g_game->get_current_player().get_symbol();

            // Submit human move

            if (g_game->submit_move(
                bgf::Move<char>(row, col, sym)
            )) {

                // Execute AI move if it is AI's turn

                g_game->step_ai();

                UpdateScreen(hwnd);
            }

            return 0;
        }
    }

    // ==================== Close Window ====================

    if (msg == WM_DESTROY) {

        if (g_bigFont) {
            DeleteObject(g_bigFont);
            g_bigFont = nullptr;
        }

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
    wc.lpszClassName = "PyramidWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "PyramidWindow",
        "Pyramid Game",
        WS_OVERLAPPEDWINDOW &
        ~WS_THICKFRAME &
        ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        440,
        400,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg;

    while (GetMessageA(&msg, nullptr, 0, 0)) {

        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}