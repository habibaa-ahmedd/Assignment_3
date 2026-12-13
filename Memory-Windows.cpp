#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Memory.h"

// ==================== Global Variables ====================

HWND g_cells[3][3];
HWND g_statusText;

HFONT g_bigFont;

std::unique_ptr<bgf::GameEngine<char>> g_game;

#define MOVE_TIMER 1

int lastRow = -1;
int lastCol = -1;

char lastSymbol = ' ';

bool hideMove = true;
bool aiPending = false;


// ==================== Update Screen ====================

void UpdateScreen(HWND hwnd) {

    auto board = g_game->get_board().get_display_matrix();

    bool isOver =
        (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {

            char symbol = board[r][c];

            // Show only the last move
            if (!hideMove &&
                r == lastRow &&
                c == lastCol) {

                symbol = lastSymbol;
            }

            char label[2] = { symbol, '\0' };

            SetWindowTextA(g_cells[r][c], label);

            // Disable buttons during animation
            EnableWindow(
                g_cells[r][c],
                !isOver && hideMove && !aiPending
            );
        }
    }

    if (isOver) {

        std::string msg = g_game->get_status_message();

        SetWindowTextA(g_statusText, msg.c_str());
    }
    else {

        std::string turn =
            "Turn: " + g_game->get_current_player().get_name();

        SetWindowTextA(g_statusText, turn.c_str());
    }
}


// ==================== Show Any Move ====================

void ShowMove(HWND hwnd, int row, int col, char symbol) {

    lastRow = row;
    lastCol = col;
    lastSymbol = symbol;

    hideMove = false;

    UpdateScreen(hwnd);

    KillTimer(hwnd, MOVE_TIMER);

    SetTimer(hwnd, MOVE_TIMER, 1000, nullptr);
}


// ==================== AI Move ====================

void PlayAIMove(HWND hwnd) {

    auto& board =
        dynamic_cast<const MemoryXOBoard&>(g_game->get_board());

    char before[3][3];

    // Save board before AI move
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {

            before[r][c] = board.get_cell(r, c);
        }
    }

    // Let framework execute AI move
    g_game->step_ai();

    // Find the new AI move
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {

            if (before[r][c] == ' ' &&
                board.get_cell(r, c) == 'O') {

                ShowMove(hwnd, r, c, 'O');

                return;
            }
        }
    }

    UpdateScreen(hwnd);
}


// ==================== Start New Game ====================

void StartGame(HWND hwnd, bool vsAI) {

    KillTimer(hwnd, MOVE_TIMER);

    lastRow = -1;
    lastCol = -1;
    lastSymbol = ' ';

    hideMove = true;
    aiPending = false;

    auto board = std::make_shared<MemoryXOBoard>();

    auto p1 = std::make_shared<bgf::Player<char>>(
        "Player X", 'X', bgf::PlayerType::HUMAN
    );

    std::shared_ptr<bgf::Player<char>> p2;

    if (vsAI) {

        p2 = std::make_shared<MemoryXOPlayer>(
            "Smart AI", 'O'
        );
    }
    else {

        p2 = std::make_shared<bgf::Player<char>>(
            "Player O", 'O', bgf::PlayerType::HUMAN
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

    // Create Window
    if (msg == WM_CREATE) {

        // Mode buttons
        CreateWindowA(
            "BUTTON", "New: Human vs AI",
            WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35,
            hwnd, (HMENU)1, nullptr, nullptr
        );

        CreateWindowA(
            "BUTTON", "New: 2 Players",
            WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35,
            hwnd, (HMENU)2, nullptr, nullptr
        );

        // Status label
        g_statusText = CreateWindowA(
            "STATIC", "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25,
            hwnd, nullptr, nullptr, nullptr
        );

        // Font
        g_bigFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );

        // 3x3 Grid
        for (int r = 0; r < 3; r++) {

            for (int c = 0; c < 3; c++) {

                int id = 100 + (r * 3 + c);

                g_cells[r][c] = CreateWindowA(
                    "BUTTON", " ",
                    WS_VISIBLE | WS_CHILD,
                    20 + c * 105,
                    95 + r * 105,
                    100, 100,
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


    // ==================== Timer ====================

    if (msg == WM_TIMER && wParam == MOVE_TIMER) {

        KillTimer(hwnd, MOVE_TIMER);

        // Hide last move
        hideMove = true;

        UpdateScreen(hwnd);

        // Check game over after showing the last move
        if (g_game->get_status() !=
            bgf::GameStatus::IN_PROGRESS) {

            std::string msg =
                g_game->get_status_message();

            MessageBoxA(
                hwnd,
                msg.c_str(),
                "Game Over",
                MB_OK
            );

            return 0;
        }

        // Execute AI after human move disappears
        if (aiPending) {

            aiPending = false;

            PlayAIMove(hwnd);
        }

        return 0;
    }


    // ==================== Button Clicks ====================

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);

        // New game: Human vs AI
        if (id == 1) {

            StartGame(hwnd, true);

            return 0;
        }

        // New game: 2 Humans
        if (id == 2) {

            StartGame(hwnd, false);

            return 0;
        }

        // Board buttons
        if (id >= 100 && id <= 108) {

            // Ignore clicks during animation
            if (!hideMove || aiPending) {
                return 0;
            }

            int row = (id - 100) / 3;
            int col = (id - 100) % 3;

            char sym =
                g_game->get_current_player().get_symbol();

            // Apply human move
            if (g_game->submit_move(
                bgf::Move<char>(row, col, sym)
            )) {

                // Check if next player is AI
                aiPending =
                    (g_game->get_status() ==
                     bgf::GameStatus::IN_PROGRESS &&
                     g_game->get_current_player().get_type()
                     == bgf::PlayerType::AI);

                // Show human move for one second
                ShowMove(hwnd, row, col, sym);
            }
        }

        return 0;
    }


    // Close Window
    if (msg == WM_DESTROY) {

        KillTimer(hwnd, MOVE_TIMER);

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
    wc.lpszClassName = "MemoryWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "MemoryWindow",
        "Memory Game",
        WS_OVERLAPPEDWINDOW &
        ~WS_THICKFRAME &
        ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        365,
        465,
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