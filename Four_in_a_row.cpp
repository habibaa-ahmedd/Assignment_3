
#include "Four_in_a_row.h"
#include <iostream>
#include <limits>
#include <algorithm>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();
    char symbol = move.get_symbol();

    if (column < 0 || column >= columns) {
        return false;
    }

    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    int row = rows - 1;

    while (row >= 0 && board[row][column] != BLANK) {
        --row;
    }

    if (row < 0) {
        return false;
    }

    board[row][column] = symbol;
    ++n_moves;

    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    const int directions[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    };

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] != symbol) {
                continue;
            }

            for (const auto& direction : directions) {
                int count = 1;

                for (int step = 1; step < 4; ++step) {
                    int newRow = row + direction[0] * step;
                    int newCol = col + direction[1] * step;

                    if (!in_bounds(newRow, newCol) ||
                        board[newRow][newCol] != symbol) {
                        break;
                    }

                    ++count;
                }

                if (count == 4) {
                    return true;
                }
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int col = 0; col < columns; ++col) {
        if (board[0][col] == BLANK) {
            moves.emplace_back(0, col, symbol);
        }
    }

    return moves;
}

FourInARowAIPlayer::FourInARowAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FourInARowAIPlayer::opponent_symbol() const {
    return this->symbol == 'X' ? 'O' : 'X';
}

bool FourInARowAIPlayer::has_four(
    const std::vector<std::vector<char>>& position,
    char symbol
) const {
    const int directions[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    };

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            if (position[row][col] != symbol) {
                continue;
            }

            for (const auto& direction : directions) {
                int count = 1;

                for (int step = 1; step < 4; ++step) {
                    int newRow = row + direction[0] * step;
                    int newCol = col + direction[1] * step;

                    if (newRow < 0 || newRow >= 6 ||
                        newCol < 0 || newCol >= 7 ||
                        position[newRow][newCol] != symbol) {
                        break;
                    }

                    ++count;
                }

                if (count == 4) {
                    return true;
                }
            }
        }
    }

    return false;
}

int FourInARowAIPlayer::evaluate_position(
    const std::vector<std::vector<char>>& position
) const {
    char ai = this->symbol;
    char opponent = opponent_symbol();

    int score = 0;

    for (int row = 0; row < 6; ++row) {
        if (position[row][3] == ai) {
            score += 6;
        }
        else if (position[row][3] == opponent) {
            score -= 6;
        }
    }

    const int directions[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    };

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            for (const auto& direction : directions) {
                int endRow = row + direction[0] * 3;
                int endCol = col + direction[1] * 3;

                if (endRow < 0 || endRow >= 6 ||
                    endCol < 0 || endCol >= 7) {
                    continue;
                }

                int aiCount = 0;
                int opponentCount = 0;
                int emptyCount = 0;

                for (int step = 0; step < 4; ++step) {
                    char cell = position[
                        row + direction[0] * step
                    ][
                        col + direction[1] * step
                    ];

                    if (cell == ai) {
                        ++aiCount;
                    }
                    else if (cell == opponent) {
                        ++opponentCount;
                    }
                    else {
                        ++emptyCount;
                    }
                }

                if (aiCount == 4) {
                    score += 100000;
                }
                else if (aiCount == 3 && emptyCount == 1) {
                    score += 120;
                }
                else if (aiCount == 2 && emptyCount == 2) {
                    score += 15;
                }

                if (opponentCount == 4) {
                    score -= 100000;
                }
                else if (opponentCount == 3 && emptyCount == 1) {
                    score -= 150;
                }
                else if (opponentCount == 2 && emptyCount == 2) {
                    score -= 20;
                }
            }
        }
    }

    return score;
}

int FourInARowAIPlayer::minimax(
    std::vector<std::vector<char>>& position,
    int depth,
    int alpha,
    int beta,
    bool maximizing
) const {
    char ai = this->symbol;
    char opponent = opponent_symbol();

    if (has_four(position, ai)) {
        return 100000 + depth;
    }

    if (has_four(position, opponent)) {
        return -100000 - depth;
    }

    if (depth == 0) {
        return evaluate_position(position);
    }

    bool hasMove = false;

    if (maximizing) {
        int bestScore = std::numeric_limits<int>::min();

        for (int col = 0; col < 7; ++col) {
            if (position[0][col] != ' ') {
                continue;
            }

            int row = 5;

            while (row >= 0 && position[row][col] != ' ') {
                --row;
            }

            if (row < 0) {
                continue;
            }

            hasMove = true;
            position[row][col] = ai;

            int score = minimax(
                position,
                depth - 1,
                alpha,
                beta,
                false
            );

            position[row][col] = ' ';

            bestScore = std::max(bestScore, score);
            alpha = std::max(alpha, bestScore);

            if (beta <= alpha) {
                break;
            }
        }

        return hasMove ? bestScore : 0;
    }
    else {
        int bestScore = std::numeric_limits<int>::max();

        for (int col = 0; col < 7; ++col) {
            if (position[0][col] != ' ') {
                continue;
            }

            int row = 5;

            while (row >= 0 && position[row][col] != ' ') {
                --row;
            }

            if (row < 0) {
                continue;
            }

            hasMove = true;
            position[row][col] = opponent;

            int score = minimax(
                position,
                depth - 1,
                alpha,
                beta,
                true
            );

            position[row][col] = ' ';

            bestScore = std::min(bestScore, score);
            beta = std::min(beta, bestScore);

            if (beta <= alpha) {
                break;
            }
        }

        return hasMove ? bestScore : 0;
    }
}

std::optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
    const bgf::Board<char>* currentBoard = this->get_board_ptr();

    if (!currentBoard) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> validMoves =
        currentBoard->get_valid_moves(this->symbol);

    if (validMoves.empty()) {
        return std::nullopt;
    }

    std::vector<std::vector<char>> position =
        currentBoard->get_board_matrix();

    const int preferredColumns[7] = {3, 2, 4, 1, 5, 0, 6};

    int bestScore = std::numeric_limits<int>::min();
    int bestColumn = -1;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (int col : preferredColumns) {
        bool valid = false;

        for (const auto& move : validMoves) {
            if (move.get_y() == col) {
                valid = true;
                break;
            }
        }

        if (!valid) {
            continue;
        }

        int row = 5;

        while (row >= 0 && position[row][col] != ' ') {
            --row;
        }

        if (row < 0) {
            continue;
        }

        position[row][col] = this->symbol;

        int score = minimax(
            position,
            5,
            alpha,
            beta,
            false
        );

        position[row][col] = ' ';

        if (score > bestScore) {
            bestScore = score;
            bestColumn = col;
        }

        alpha = std::max(alpha, bestScore);
    }

    if (bestColumn == -1) {
        return std::nullopt;
    }

    return bgf::Move<char>(0, bestColumn, this->symbol);
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol
            );
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<FourInARowAIPlayer>(
                name, symbol
            );
        }

        return std::make_shared<bgf::Player<char>>(
            name, symbol, bgf::PlayerType::HUMAN
        );
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
FourInARowConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {
    int column;

    std::cout << "\n" << player.get_name()
              << " (" << player.get_symbol()
              << "), enter column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        std::cout << "Invalid input. Enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, column, player.get_symbol());
}
