
#include "Infinity.h"
#include <algorithm>
#include <iostream>
#include <limits>

InfinityTicTacToeBoard::InfinityTicTacToeBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityTicTacToeBoard::update_board(
    const bgf::Move<char>& move
) {
    int row = move.get_x();
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, col) ||
        (symbol != 'X' && symbol != 'O') ||
        board[row][col] != BLANK) {
        return false;
    }

    board[row][col] = symbol;
    movesQueue.push({row, col});
    ++n_moves;

    if (movesQueue.size() > 6) {
        auto oldest = movesQueue.front();
        movesQueue.pop();

        board[oldest.first][oldest.second] = BLANK;
    }

    return true;
}

bool InfinityTicTacToeBoard::is_win(
    const bgf::Player<char>& player
) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s)
            return true;

        if (board[0][i] == s && board[1][i] == s && board[2][i] == s)
            return true;
    }

    return
        (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityTicTacToeBoard::is_draw(
    const bgf::Player<char>& player
) const {
    return false;
}

std::vector<bgf::Move<char>>
InfinityTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }

    return moves;
}

const std::queue<std::pair<int, int>>&
InfinityTicTacToeBoard::get_moves_queue() const {
    return movesQueue;
}

InfinityTicTacToeAIPlayer::InfinityTicTacToeAIPlayer(
    const std::string& name,
    char symbol
) : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

static bool check_winner(
    const std::array<std::array<char, 3>, 3>& b,
    char s
) {
    for (int i = 0; i < 3; ++i) {
        if (b[i][0] == s && b[i][1] == s && b[i][2] == s)
            return true;

        if (b[0][i] == s && b[1][i] == s && b[2][i] == s)
            return true;
    }

    return
        (b[0][0] == s && b[1][1] == s && b[2][2] == s) ||
        (b[0][2] == s && b[1][1] == s && b[2][0] == s);
}

struct InfinityState {
    std::array<std::array<char, 3>, 3> board{};
    std::queue<std::pair<int, int>> history;
};

static InfinityState simulate_move(
    const InfinityState& state,
    int row,
    int col,
    char symbol
) {
    InfinityState next = state;

    next.board[row][col] = symbol;
    next.history.push({row, col});

    if (next.history.size() > 6) {
        auto oldest = next.history.front();
        next.history.pop();

        next.board[oldest.first][oldest.second] = ' ';
    }

    return next;
}

static int minimax(
    const InfinityState& state,
    char ai,
    char opponent,
    int depth,
    int alpha,
    int beta,
    bool maximizing
) {
    if (check_winner(state.board, ai))
        return 100 - depth;

    if (check_winner(state.board, opponent))
        return depth - 100;

    if (depth >= 12)
        return 0;

    char current = maximizing ? ai : opponent;

    int best = maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    bool foundMove = false;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (state.board[r][c] != ' ')
                continue;

            foundMove = true;

            InfinityState next = simulate_move(
                state, r, c, current
            );

            int score = minimax(
                next,
                ai,
                opponent,
                depth + 1,
                alpha,
                beta,
                !maximizing
            );

            if (maximizing) {
                best = std::max(best, score);
                alpha = std::max(alpha, best);
            }
            else {
                best = std::min(best, score);
                beta = std::min(beta, best);
            }

            if (beta <= alpha)
                return best;
        }
    }

    if (!foundMove)
        return 0;

    return best;
}

std::optional<bgf::Move<char>>
InfinityTicTacToeAIPlayer::choose_move() {

    const auto* gameBoard =
        dynamic_cast<const InfinityTicTacToeBoard*>(
            this->get_board_ptr()
        );

    if (!gameBoard)
        return std::nullopt;

    char ai = get_symbol();
    char opponent = ai == 'X' ? 'O' : 'X';

    InfinityState initial;

    const auto& matrix = gameBoard->get_board_matrix();

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            initial.board[r][c] = matrix[r][c];
        }
    }

    initial.history = gameBoard->get_moves_queue();

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> bestMove;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (initial.board[r][c] != ' ')
                continue;

            InfinityState next = simulate_move(
                initial, r, c, ai
            );

            int score = minimax(
                next,
                ai,
                opponent,
                1,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max(),
                false
            );

            if (score > bestScore) {
                bestScore = score;
                bestMove.emplace(r, c, ai);
            }
        }
    }

    return bestMove;
}

InfinityTicTacToeConsoleUI::InfinityTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
InfinityTicTacToeConsoleUI::setup_players() {

    auto create_player = [this](
        const std::string& label,
        char symbol
    ) -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol
            );

        case bgf::PlayerType::AI:
            return std::make_shared<InfinityTicTacToeAIPlayer>(
                name, symbol
            );

        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
InfinityTicTacToeConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {
    int row, col;

    std::cout << "\n" << player.get_name()
              << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> col) ||
           row < 0 || row > 2 ||
           col < 0 || col > 2) {

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Enter row and column (0 to 2): ";
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
