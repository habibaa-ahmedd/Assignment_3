#include "Ultimate.h"
#include <cctype>
#include <iostream>
#include <limits>

UTTTBoard::UTTTBoard()
    : bgf::Board<char>(9, 9, BLANK)
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            sub_winner[i][j] = BLANK;
        }
    }
}

bool UTTTBoard::sub_has_line(int bx, int by, char s) const
{
    const int r = bx * 3;
    const int c = by * 3;

    for (int i = 0; i < 3; ++i)
    {
        if ((board[r + i][c] == s && board[r + i][c + 1] == s && board[r + i][c + 2] == s) ||
            (board[r][c + i] == s && board[r + 1][c + i] == s && board[r + 2][c + i] == s))
        {
            return true;
        }
    }

    return (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) ||
           (board[r][c + 2] == s && board[r + 1][c + 1] == s && board[r + 2][c] == s);
}

bool UTTTBoard::sub_is_full(int bx, int by) const
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (board[bx * 3 + i][by * 3 + j] == BLANK)
            {
                return false;
            }
        }
    }
    return true;
}

bool UTTTBoard::main_has_line(char s) const
{
    for (int i = 0; i < 3; ++i)
    {
        if ((sub_winner[i][0] == s && sub_winner[i][1] == s && sub_winner[i][2] == s) ||
            (sub_winner[0][i] == s && sub_winner[1][i] == s && sub_winner[2][i] == s))
        {
            return true;
        }
    }

    return (sub_winner[0][0] == s && sub_winner[1][1] == s && sub_winner[2][2] == s) ||
           (sub_winner[0][2] == s && sub_winner[1][1] == s && sub_winner[2][0] == s);
}

bool UTTTBoard::update_board(const bgf::Move<char> &move)
{
    const int x = move.get_x();
    const int y = move.get_y();
    const char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    const int bx = x / 3;
    const int by = y / 3;

    if (sub_winner[bx][by] != BLANK)
    {
        return false;
    }

    if (next_bx != -1 && (bx != next_bx || by != next_by))
    {
        return false;
    }

    history.push_back(Record{x, y, next_bx, next_by, sub_winner[bx][by]});

    board[x][y] = sym;
    ++n_moves;

    if (sub_has_line(bx, by, sym))
    {
        sub_winner[bx][by] = sym;
    }
    else if (sub_is_full(bx, by))
    {
        sub_winner[bx][by] = DRAWN;
    }

    const int nx = x % 3;
    const int ny = y % 3;
    if (sub_winner[nx][ny] != BLANK)
    {
        next_bx = -1;
        next_by = -1;
    }
    else
    {
        next_bx = nx;
        next_by = ny;
    }

    return true;
}

bool UTTTBoard::undo_move(const bgf::Move<char> &move)
{
    if (history.empty())
    {
        return false;
    }

    const Record &rec = history.back();
    if (rec.x != move.get_x() || rec.y != move.get_y())
    {
        return false;
    }

    board[rec.x][rec.y] = BLANK;
    sub_winner[rec.x / 3][rec.y / 3] = rec.prev_sub_winner;
    next_bx = rec.prev_next_bx;
    next_by = rec.prev_next_by;
    --n_moves;

    history.pop_back();
    return true;
}

bool UTTTBoard::is_win(const bgf::Player<char> &player) const
{
    return main_has_line(player.get_symbol());
}

bool UTTTBoard::is_draw(const bgf::Player<char> & /*player*/) const
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (sub_winner[i][j] == BLANK)
            {
                return false;
            }
        }
    }

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            const char w = sub_winner[i][j];
            if (w != DRAWN && main_has_line(w))
            {
                return false;
            }
        }
    }
    return true;
}

std::unique_ptr<bgf::Board<char>> UTTTBoard::clone() const
{
    return std::make_unique<UTTTBoard>(*this);
}

std::vector<bgf::Move<char>> UTTTBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int bx = 0; bx < 3; ++bx)
    {
        for (int by = 0; by < 3; ++by)
        {
            if (sub_winner[bx][by] != BLANK)
                continue;
            if (next_bx != -1 && (bx != next_bx || by != next_by))
                continue;

            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 3; ++j)
                {
                    const int x = bx * 3 + i;
                    const int y = by * 3 + j;
                    if (board[x][y] == BLANK)
                    {
                        moves.emplace_back(x, y, symbol);
                    }
                }
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> UTTTBoard::get_display_matrix() const
{
    std::vector<std::vector<char>> display = board;

    for (int bx = 0; bx < 3; ++bx)
    {
        for (int by = 0; by < 3; ++by)
        {
            const char w = sub_winner[bx][by];
            if (w == BLANK || w == DRAWN)
                continue;

            const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(w)));
            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 3; ++j)
                {
                    char &cell = display[bx * 3 + i][by * 3 + j];
                    if (cell == BLANK)
                    {
                        cell = lower;
                    }
                }
            }
        }
    }
    return display;
}

UTTTConsoleUI::UTTTConsoleUI()
    : bgf::ConsoleUI<char>(1)
{
}

void UTTTConsoleUI::display_board_matrix(const std::vector<std::vector<char>> &matrix) const
{
    if (matrix.size() != 9)
        return;

    const std::string sep = "   +-------+-------+-------+\n";

    std::cout << "\n     ";
    for (int j = 0; j < 9; ++j)
    {
        std::cout << j << ' ';
        if (j % 3 == 2 && j != 8)
            std::cout << "  ";
    }
    std::cout << "\n";

    for (int i = 0; i < 9; ++i)
    {
        if (i % 3 == 0)
            std::cout << sep;
        std::cout << ' ' << i << " |";
        for (int j = 0; j < 9; ++j)
        {
            const char c = matrix[i][j];
            std::cout << ' ' << (c == ' ' ? '.' : c);
            if (j % 3 == 2)
                std::cout << " |";
        }
        std::cout << "\n";
    }
    std::cout << sep << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> UTTTConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            display_message("Smart AI is not available for this game. Using Random computer instead.");
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> UTTTConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 8): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 8 || y < 0 || y > 8)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 8: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}