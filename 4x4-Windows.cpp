#define NOMINMAX

#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "4x4.h"

// ==================== Global Variables ====================

HWND g_cells[4][4];
HWND g_statusText;

HFONT g_bigFont = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_game;

// Selected token position
int g_selectedRow = -1;
int g_selectedCol = -1;


// ==================== Update Screen ====================

void UpdateScreen(HWND hwnd) {

    const auto board = g_game->get_board().get_display_matrix();

    bool isOver =
        (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 4; ++r) {

        for (int c = 0; c < 4; ++c) {

            char label[3] = { board[r][c], '\0', '\0' };

            // Show selected token
            if (r == g_selectedRow && c == g_selectedCol) {
                label[1] = '*';
            }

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

        if (g_selectedRow != -1) {
            turn += " - Select destination";
        }
        else {
            turn += " - Select your token";
        }

        SetWindowTextA(g_statusText, turn.c_str());
    }
}


// ==================== Start New Game ====================

void StartGame(HWND hwnd, bool vsAI) {

    // Reset selected token
    g_selectedRow = -1;
    g_selectedCol = -1;

    auto board = std::make_shared<XO4x4Board>();

    auto p1 = std::make_shared<bgf::Player<char>>(
        "Player X",
        'X',
        bgf::PlayerType::HUMAN
    );

    std::shared_ptr<bgf::Player<char>> p2;

    if (vsAI) {

        p2 = std::make_shared<XO4x4Player>(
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

    // Windows handles the UI
    g_game = std::make_unique<bgf::GameEngine<char>>(
        board,
        std::array{ p1, p2 },
        nullptr
    );

    UpdateScreen(hwnd);
}


// ==================== Handle Player Move ====================

void HandleCellClick(HWND hwnd, int row, int col) {

    if (!g_game)
        return;

    if (g_game->get_status() != bgf::GameStatus::IN_PROGRESS)
        return;

    char sym = g_game->get_current_player().get_symbol();

    const auto board =
        g_game->get_board().get_display_matrix();

    char cell = board[row][col];


    // =================================
    // First click: Select a token
    // =================================

    if (g_selectedRow == -1) {

        if (cell == sym) {

            g_selectedRow = row;
            g_selectedCol = col;

            UpdateScreen(hwnd);
        }

        return;
    }


    // =================================
    // Select another token
    // =================================

    if (cell == sym) {

        g_selectedRow = row;
        g_selectedCol = col;

        UpdateScreen(hwnd);

        return;
    }


    // =================================
    // Click selected token again
    // to cancel selection
    // =================================

    if (row == g_selectedRow &&
        col == g_selectedCol) {

        g_selectedRow = -1;
        g_selectedCol = -1;

        UpdateScreen(hwnd);

        return;
    }


    // =================================
    // Second click: Select destination
    // =================================

    if (cell == ' ') {

        bgf::Move<char> move(
            row,
            col,
            sym,
            g_selectedRow,
            g_selectedCol
        );

        // Submit move to framework
        if (g_game->submit_move(move)) {

            // Reset selection
            g_selectedRow = -1;
            g_selectedCol = -1;

            // Let AI play automatically
            if (g_game->get_status() ==
                bgf::GameStatus::IN_PROGRESS) {

                g_game->step_ai();
            }

            UpdateScreen(hwnd);
        }
        else {

            // Invalid move: keep the selected token
            UpdateScreen(hwnd);
        }
    }
}


// ==================== Window Procedure ====================

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {

    if (msg == WM_CREATE) {

        // New game buttons

        CreateWindowA(
            "BUTTON",
            "New: Human vs AI",
            WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35,
            hwnd,
            (HMENU)1,
            nullptr,
            nullptr
        );

        CreateWindowA(
            "BUTTON",
            "New: 2 Players",
            WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35,
            hwnd,
            (HMENU)2,
            nullptr,
            nullptr
        );


        // Status label

        g_statusText = CreateWindowA(
            "STATIC",
            "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25,
            hwnd,
            nullptr,
            nullptr,
            nullptr
        );


        // Font for X and O

        g_bigFont = CreateFontA(
            56,
            0, 0, 0,
            FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );


        // Create 4x4 board buttons

        for (int r = 0; r < 4; ++r) {

            for (int c = 0; c < 4; ++c) {

                int id = 100 + (r * 4 + c);

                g_cells[r][c] = CreateWindowA(
                    "BUTTON",
                    " ",
                    WS_VISIBLE | WS_CHILD,
                    20 + c * 105,
                    95 + r * 105,
                    100,
                    100,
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
            }
        }


        // Start Human vs AI by default

        StartGame(hwnd, true);

        return 0;
    }


    // ==================== Button Clicks ====================

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);


        // New Human vs AI

        if (id == 1) {

            StartGame(hwnd, true);

            return 0;
        }


        // New 2 Players

        if (id == 2) {

            StartGame(hwnd, false);

            return 0;
        }


        // Board buttons

        if (id >= 100 && id <= 115) {

            int row = (id - 100) / 4;
            int col = (id - 100) % 4;

            HandleCellClick(hwnd, row, col);

            return 0;
        }

        return 0;
    }


    // ==================== Close Window ====================

    if (msg == WM_DESTROY) {

        if (g_bigFont)
            DeleteObject(g_bigFont);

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
    wc.lpszClassName = "4x4Window";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);


    HWND hwnd = CreateWindowA(
        "4x4Window",
        "4x4 Game",
        WS_OVERLAPPEDWINDOW &
        ~WS_THICKFRAME &
        ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        465,
        535,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );


    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);


    MSG msg;

    while (GetMessageA(&msg, nullptr, 0, 0)) {

        TranslateMessage(&msg);

        DispatchMessageA(&msg);
    }

    return 0;
}