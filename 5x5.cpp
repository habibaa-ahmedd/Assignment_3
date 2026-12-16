#include "5x5.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace
{
    const int TOTAL_MOVES = 24;
    const int MAX_DEPTH = 3;
    using Cell = std::pair<int, int>;
    using Line = std::array<Cell, 3>;

    const std::vector<Line> &winning_lines()
    {
        static const std::vector<Line> lines = []
        {
            std::vector<Line> result;
            const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

            for (int r = 0; r < 5; ++r)
            {
                for (int c = 0; c < 5; ++c)
                {
                    for (const auto &d : dirs)
                    {
                        int end_r = r + 2 * d[0];
                        int end_c = c + 2 * d[1];
                        if (end_r < 0 || end_r > 4 || end_c < 0 || end_c > 4)
                            continue;

                        result.push_back({Cell{r, c},
                                          Cell{r + d[0], c + d[1]},
                                          Cell{end_r, end_c}});
                    }
                }
            }
            return result;
        }();
        return lines;
    }
}

// ==================== XO5x5Board ====================

XO5x5Board::XO5x5Board()
    : bgf::Board<char>(5, 5, BLANK)
{
}

bool XO5x5Board::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (n_moves >= TOTAL_MOVES)
        return false;
    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool XO5x5Board::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
        return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Count every group of three equal marks in a row, column or diagonal.
int XO5x5Board::count_sequences(char s) const
{
    int count = 0;

    for (const auto &line : winning_lines())
    {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s)
        {
            ++count;
        }
    }
    return count;
}

// After the 24th move, the player with more sequences wins.
bool XO5x5Board::is_win(const bgf::Player<char> &player) const
{
    if (n_moves < TOTAL_MOVES)
        return false;

    char me = player.get_symbol();
    char other = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) > count_sequences(other);
}

bool XO5x5Board::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves < TOTAL_MOVES)
        return false;

    char me = player.get_symbol();
    char other = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) < count_sequences(other);
}

bool XO5x5Board::is_draw(const bgf::Player<char> &player) const
{
    if (n_moves < TOTAL_MOVES)
        return false;

    char me = player.get_symbol();
    char other = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) == count_sequences(other);
}

std::unique_ptr<bgf::Board<char>> XO5x5Board::clone() const
{
    return std::make_unique<XO5x5Board>(*this);
}

std::vector<bgf::Move<char>> XO5x5Board::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= TOTAL_MOVES)
        return moves;

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== XO5x5MinimaxPlayer ====================

XO5x5MinimaxPlayer::XO5x5MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char XO5x5MinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO5x5MinimaxPlayer::minimax(XO5x5Board &sim_board, int depth, bool is_maximizing) const
{
    if (sim_board.get_n_moves() == TOTAL_MOVES || depth >= MAX_DEPTH)
    {
        return sim_board.count_sequences(this->symbol) - sim_board.count_sequences(opponent_symbol());
    }

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto &move : sim_board.get_valid_moves(this->symbol))
        {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto &move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> XO5x5MinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = board->clone();
    XO5x5Board *sim_board = dynamic_cast<XO5x5Board *>(copy.get());
    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XO5x5ConsoleUI ====================

XO5x5ConsoleUI::XO5x5ConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO5x5ConsoleUI::setup_players()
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
            return std::make_shared<XO5x5MinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> XO5x5ConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
