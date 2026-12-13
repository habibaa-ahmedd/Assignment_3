#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Numerical.h"

// ==================== Global Variables ====================

HWND g_cells[3][3];
HWND g_statusText;

HFONT g_bigFont = nullptr;

HWND g_picker = nullptr;
HWND g_mainHwnd = nullptr;

int g_pendingRow = -1;
int g_pendingCol = -1;

bool g_vsAI = true;

std::unique_ptr<bgf::GameEngine<int>> g_game;

// ==================== Update Screen ====================

void UpdateScreen(HWND hwnd) {

    const auto board = g_game->get_board().get_display_matrix();

    bool isOver =
        (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {

            std::string label;

            if (board[r][c] == 0)
                label = "";
            else
                label = std::to_string(board[r][c]);

            SetWindowTextA(g_cells[r][c], label.c_str());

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

// ==================== Start New Game ====================

void StartGame(HWND hwnd, bool vsAI) {

    if (g_picker) {
        DestroyWindow(g_picker);
        g_picker = nullptr;
    }

    g_pendingRow = -1;
    g_pendingCol = -1;

    g_vsAI = vsAI;

    auto board = std::make_shared<NumericalXOBoard>();

    auto p1 = std::make_shared<bgf::Player<int>>(
        "Player 1", 1, bgf::PlayerType::HUMAN
    );

    std::shared_ptr<bgf::Player<int>> p2;

    if (vsAI) {

        p2 = std::make_shared<NumericalXOPlayer>(
            "Smart AI", 2
        );
    }
    else {

        p2 = std::make_shared<bgf::Player<int>>(
            "Player 2", 2, bgf::PlayerType::HUMAN
        );
    }

    g_game = std::make_unique<bgf::GameEngine<int>>(
        board,
        std::array{ p1, p2 },
        nullptr
    );

    UpdateScreen(hwnd);
}

// ==================== Check Used Number ====================

bool IsNumberUsed(int number) {

    const auto& board = g_game->get_board().get_board_matrix();

    for (const auto& row : board) {
        for (int cell : row) {
            if (cell == number)
                return true;
        }
    }

    return false;
}

// ==================== Open Number Picker ====================

void OpenNumberPicker(HWND hwnd, int row, int col) {

    if (g_picker)
        return;

    g_pendingRow = row;
    g_pendingCol = col;

    int symbol = g_game->get_current_player().get_symbol();

    bool isOdd = (symbol % 2 != 0);

    std::string title = "Choose Your Number";

    g_picker = CreateWindowExA(
        WS_EX_DLGMODALFRAME,
        "NumberPickerWindow",
        title.c_str(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT,
        330, 175,
        hwnd,
        nullptr,
        GetModuleHandleA(nullptr),
        nullptr
    );

    if (!g_picker) {
        g_pendingRow = -1;
        g_pendingCol = -1;
        MessageBoxA(hwnd, "Could not open number picker.",
            "Error", MB_OK | MB_ICONERROR);
        return;
    }

    std::string prompt = isOdd
        ? "Choose an odd number:"
        : "Choose an even number:";

    CreateWindowA(
        "STATIC",
        prompt.c_str(),
        WS_VISIBLE | WS_CHILD | SS_CENTER,
        10, 12, 295, 25,
        g_picker,
        nullptr,
        nullptr,
        nullptr
    );

    int numbers[5] = { 1, 2, 3, 4, 5 };

    int count = 0;

    if (isOdd) {
        numbers[0] = 1;
        numbers[1] = 3;
        numbers[2] = 5;
        numbers[3] = 7;
        numbers[4] = 9;
        count = 5;
    }
    else {
        numbers[0] = 2;
        numbers[1] = 4;
        numbers[2] = 6;
        numbers[3] = 8;
        count = 4;
    }

    int startX = 20 + (5 - count) * 27;

    for (int i = 0; i < count; ++i) {

        int number = numbers[i];

        HWND btn = CreateWindowA(
            "BUTTON",
            std::to_string(number).c_str(),
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            startX + i * 55,
            45,
            48,
            45,
            g_picker,
            (HMENU)(INT_PTR)(200 + number),
            nullptr,
            nullptr
        );

        if (IsNumberUsed(number))
            EnableWindow(btn, FALSE);
    }

    CreateWindowA(
        "BUTTON",
        "Cancel",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        120, 105, 85, 30,
        g_picker,
        (HMENU)(INT_PTR)299,
        nullptr,
        nullptr
    );

    RECT mainRect;
    GetWindowRect(hwnd, &mainRect);

    int x = mainRect.left +
        (mainRect.right - mainRect.left - 330) / 2;

    int y = mainRect.top +
        (mainRect.bottom - mainRect.top - 175) / 2;

    SetWindowPos(
        g_picker,
        HWND_TOP,
        x, y, 330, 175,
        SWP_SHOWWINDOW
    );
}

// ==================== Number Picker Window ====================

LRESULT CALLBACK PickerProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);

        // Cancel button
        if (id == 299) {

            DestroyWindow(hwnd);

            return 0;
        }

        // Number buttons: IDs 201 to 209
        if (id >= 201 && id <= 209) {

            int number = id - 200;

            if (!g_game ||
                g_game->get_status() != bgf::GameStatus::IN_PROGRESS)
                return 0;

            int symbol =
                g_game->get_current_player().get_symbol();

            // Check correct parity
            if (number % 2 != symbol % 2)
                return 0;

            bgf::Move<int> move(
                g_pendingRow,
                g_pendingCol,
                number
            );

            if (g_game->submit_move(move)) {

                g_pendingRow = -1;
                g_pendingCol = -1;

                DestroyWindow(hwnd);
                g_picker = nullptr;

                // Let AI play automatically
                if (g_vsAI &&
                    g_game->get_status() ==
                    bgf::GameStatus::IN_PROGRESS) {

                    g_game->step_ai();
                }

                UpdateScreen(g_mainHwnd);
            }

            return 0;
        }
    }

    if (msg == WM_CLOSE) {

        g_pendingRow = -1;
        g_pendingCol = -1;

        DestroyWindow(hwnd);

        return 0;
    }

    if (msg == WM_DESTROY) {

        if (g_picker == hwnd)
            g_picker = nullptr;

        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ==================== Main Window Procedure ====================

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {

    if (msg == WM_CREATE) {

        // Mode buttons
        CreateWindowA(
            "BUTTON", "New: Human vs AI",
            WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35,
            hwnd, (HMENU)(INT_PTR)1,
            nullptr, nullptr
        );

        CreateWindowA(
            "BUTTON", "New: 2 Players",
            WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35,
            hwnd, (HMENU)(INT_PTR)2,
            nullptr, nullptr
        );

        // Status label
        g_statusText = CreateWindowA(
            "STATIC", "Turn: Player 1",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25,
            hwnd, nullptr, nullptr, nullptr
        );

        // Big font
        g_bigFont = CreateFontA(
            56, 0, 0, 0,
            FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS,
            "Segoe UI"
        );

        // 3x3 Grid
        for (int r = 0; r < 3; ++r) {

            for (int c = 0; c < 3; ++c) {

                int id = 100 + r * 3 + c;

                g_cells[r][c] = CreateWindowA(
                    "BUTTON", "",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    20 + c * 105,
                    95 + r * 105,
                    100, 100,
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

        StartGame(hwnd, true);

        return 0;
    }

    if (msg == WM_COMMAND) {

        int id = LOWORD(wParam);

        // New Human vs AI
        if (id == 1) {
            StartGame(hwnd, true);
            return 0;
        }

        // New Human vs Human
        if (id == 2) {
            StartGame(hwnd, false);
            return 0;
        }

        // Board cell clicked
        if (id >= 100 && id <= 108) {

            if (!g_game ||
                g_game->get_status() != bgf::GameStatus::IN_PROGRESS)
                return 0;

            if (g_picker)
                return 0;

            int row = (id - 100) / 3;
            int col = (id - 100) % 3;

            // Check if cell is empty
            if (g_game->get_board().get_cell(row, col) != 0)
                return 0;

            // Open number selection window
            OpenNumberPicker(hwnd, row, col);

            return 0;
        }

        return 0;
    }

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

    // Register number picker class
    WNDCLASSA pickerClass = {};

    pickerClass.lpfnWndProc = PickerProc;
    pickerClass.hInstance = hInstance;
    pickerClass.lpszClassName = "NumberPickerWindow";
    pickerClass.hbrBackground =
        (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&pickerClass);

    // Register main window class
    WNDCLASSA wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "NumericalWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "NumericalWindow",
        "Numerical Tic Tac Toe",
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

    if (!hwnd)
        return 0;

    g_mainHwnd = hwnd;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;

    while (GetMessageA(&msg, nullptr, 0, 0)) {

        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}