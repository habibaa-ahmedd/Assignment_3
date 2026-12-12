
#include "SUS_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <random>

namespace {

int minimax(
    const bgf::SUSBoard& current,
    char turn,
    char aiSymbol,
    int alpha,
    int beta
) {

    auto moves = current.get_valid_moves(turn);

    if (moves.empty()) {

        int difference =
            current.get_score('S') - current.get_score('U');

        return (aiSymbol == 'S') ? difference : -difference;
    }

    bool maximizing = (turn == aiSymbol);

    int best = maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    for (const auto& move : moves) {

        auto copiedBoard = current.clone();

        auto* nextBoard =
            dynamic_cast<bgf::SUSBoard*>(copiedBoard.get());

        if (nextBoard == nullptr ||
            !nextBoard->update_board(move)) {
            continue;
        }

        char nextTurn = (turn == 'S') ? 'U' : 'S';

        int value = minimax(
            *nextBoard,
            nextTurn,
            aiSymbol,
            alpha,
            beta
        );

        if (maximizing) {

            best = std::max(best, value);

            alpha = std::max(alpha, best);

        }
        else {

            best = std::min(best, value);

            beta = std::min(beta, best);

        }

        if (beta <= alpha) {
            break;
        }
    }

    return best;
}

}


namespace bgf {


SUSBoard::SUSBoard()
    : Board<char>(3, 3, '.'),
      scoreS(0),
      scoreU(0) {

    counted.fill(false);
}


int SUSBoard::count_new_sus(int x, int y, char symbol) {

    const int lines[8][3][2] = {

        {{0,0}, {0,1}, {0,2}},
        {{1,0}, {1,1}, {1,2}},
        {{2,0}, {2,1}, {2,2}},

        {{0,0}, {1,0}, {2,0}},
        {{0,1}, {1,1}, {2,1}},
        {{0,2}, {1,2}, {2,2}},

        {{0,0}, {1,1}, {2,2}},
        {{0,2}, {1,1}, {2,0}}

    };

    int points = 0;

    for (int i = 0; i < 8; i++) {

        bool containsMove = false;

        for (int j = 0; j < 3; j++) {

            if (lines[i][j][0] == x &&
                lines[i][j][1] == y) {

                containsMove = true;
            }
        }

        if (!containsMove || counted[i]) {
            continue;
        }

        char a = board[lines[i][0][0]][lines[i][0][1]];

        char b = board[lines[i][1][0]][lines[i][1][1]];

        char c = board[lines[i][2][0]][lines[i][2][1]];

        if (a == 'S' && b == 'U' && c == 'S') {

            counted[i] = true;

            points++;
        }
    }

    if (symbol == 'S') {
        scoreS += points;
    }
    else {
        scoreU += points;
    }

    return points;
}


bool SUSBoard::update_board(const Move<char>& move) {

    int x = move.get_x();

    int y = move.get_y();

    char symbol = move.get_symbol();

    if (!in_bounds(x, y)) {
        return false;
    }

    if (move.has_origin()) {
        return false;
    }

    if (symbol != 'S' && symbol != 'U') {
        return false;
    }

    if (board[x][y] != '.') {
        return false;
    }

    board[x][y] = symbol;

    n_moves++;

    count_new_sus(x, y, symbol);

    return true;
}


bool SUSBoard::is_win(const Player<char>& player) const {

    if (n_moves != 9) {
        return false;
    }

    if (player.get_symbol() == 'S') {
        return scoreS > scoreU;
    }

    if (player.get_symbol() == 'U') {
        return scoreU > scoreS;
    }

    return false;
}


bool SUSBoard::is_lose(const Player<char>& player) const {

    if (n_moves != 9) {
        return false;
    }

    if (player.get_symbol() == 'S') {
        return scoreS < scoreU;
    }

    if (player.get_symbol() == 'U') {
        return scoreU < scoreS;
    }

    return false;
}


bool SUSBoard::is_draw(const Player<char>& player) const {

    return n_moves == 9 && scoreS == scoreU;
}


int SUSBoard::get_score(char symbol) const {

    if (symbol == 'S') {
        return scoreS;
    }

    if (symbol == 'U') {
        return scoreU;
    }

    return 0;
}


bool SUSBoard::undo_move(const Move<char>& move) {

    int x = move.get_x();

    int y = move.get_y();

    char symbol = move.get_symbol();

    if (!in_bounds(x, y)) {
        return false;
    }

    if (board[x][y] != symbol) {
        return false;
    }

    const int lines[8][3][2] = {

        {{0,0}, {0,1}, {0,2}},
        {{1,0}, {1,1}, {1,2}},
        {{2,0}, {2,1}, {2,2}},

        {{0,0}, {1,0}, {2,0}},
        {{0,1}, {1,1}, {2,1}},
        {{0,2}, {1,2}, {2,2}},

        {{0,0}, {1,1}, {2,2}},
        {{0,2}, {1,1}, {2,0}}

    };

    for (int i = 0; i < 8; i++) {

        bool containsMove = false;

        for (int j = 0; j < 3; j++) {

            if (lines[i][j][0] == x &&
                lines[i][j][1] == y) {

                containsMove = true;
            }
        }

        if (containsMove && counted[i]) {

            counted[i] = false;

            if (symbol == 'S') {
                scoreS--;
            }
            else {
                scoreU--;
            }
        }
    }

    board[x][y] = '.';

    n_moves--;

    return true;
}


std::unique_ptr<Board<char>> SUSBoard::clone() const {

    return std::make_unique<SUSBoard>(*this);
}


std::vector<Move<char>> SUSBoard::get_valid_moves(char symbol) const {

    std::vector<Move<char>> moves;

    if (symbol != 'S' && symbol != 'U') {
        return moves;
    }

    for (int i = 0; i < rows; i++) {

        for (int j = 0; j < columns; j++) {

            if (board[i][j] == '.') {

                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}


SmartPlayer::SmartPlayer(
    const std::string& name,
    char symbol
)
    : Player<char>(name, symbol, PlayerType::AI) {
}


std::optional<Move<char>> SmartPlayer::choose_move() {

    const SUSBoard* susBoard =
        dynamic_cast<const SUSBoard*>(get_board_ptr());

    if (susBoard == nullptr) {
        return std::nullopt;
    }

    auto moves = susBoard->get_valid_moves(get_symbol());

    if (moves.empty()) {
        return std::nullopt;
    }

    int bestValue = std::numeric_limits<int>::min();

    std::vector<Move<char>> bestMoves;

    for (const auto& move : moves) {

        auto copiedBoard = susBoard->clone();

        auto* nextBoard =
            dynamic_cast<SUSBoard*>(copiedBoard.get());

        if (nextBoard == nullptr ||
            !nextBoard->update_board(move)) {
            continue;
        }

        char nextTurn =
            (get_symbol() == 'S') ? 'U' : 'S';

        int value = minimax(
            *nextBoard,
            nextTurn,
            get_symbol(),
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max()
        );

        if (value > bestValue) {

            bestValue = value;

            bestMoves.clear();

            bestMoves.push_back(move);
        }
        else if (value == bestValue) {

            bestMoves.push_back(move);
        }
    }

    if (bestMoves.empty()) {
        return std::nullopt;
    }

    static std::mt19937 generator(std::random_device{}());

    std::uniform_int_distribution<size_t> distribution(
        0, bestMoves.size() - 1
    );

    return bestMoves[distribution(generator)];
}


SUSConsoleUI::SUSConsoleUI()
    : ConsoleUI<char>(3) {
}


std::array<std::shared_ptr<Player<char>>, 2>
SUSConsoleUI::setup_players() {

    std::array<std::shared_ptr<Player<char>>, 2> players;

    char symbols[2] = {'S', 'U'};

    for (int i = 0; i < 2; i++) {

        std::string label =
            (i == 0) ? "Player 1" : "Player 2";

        std::string name = prompt_player_name(label);

        int choice;

        std::cout << "\nChoose player type:\n";

        std::cout << "1. Human\n";

        std::cout << "2. Random Computer\n";

        std::cout << "3. Smart AI\n";

        std::cout << "> ";

        while (!(std::cin >> choice) ||
               choice < 1 || choice > 3) {

            std::cin.clear();

            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            std::cout << "Invalid choice. Enter 1, 2 or 3: ";
        }

        if (choice == 1) {

            players[i] = std::make_shared<Player<char>>(
                name,
                symbols[i],
                PlayerType::HUMAN
            );

        }
        else if (choice == 2) {

            players[i] = std::make_shared<RandomPlayer<char>>(
                name,
                symbols[i]
            );

        }
        else {

            players[i] = std::make_shared<SmartPlayer>(
                name,
                symbols[i]
            );

        }

        std::cout << name
                  << " will play with "
                  << symbols[i]
                  << "\n\n";
    }

    return players;
}


std::optional<Move<char>>
SUSConsoleUI::get_human_move(const Player<char>& player) {

    int x, y;

    std::cout << player.get_name()
              << " (" << player.get_symbol()
              << "), enter row and column: ";

    if (!(std::cin >> x >> y)) {

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        return std::nullopt;
    }

    return Move<char>(x, y, player.get_symbol());
}

}
