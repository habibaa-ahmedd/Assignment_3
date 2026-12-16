#include "Diamond.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

namespace {
    constexpr int DIRECTIONS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    constexpr int MIN_MARKS_TO_WIN = 6;

    std::mt19937& rng() {
        static std::mt19937 gen{ std::random_device{}() };
        return gen;
    }
}

// ==================== DiamondXOBoard ====================

DiamondXOBoard::DiamondXOBoard()
    : bgf::Board<char>(5, 5, ' ') {
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (std::abs(r - 2) + std::abs(c - 2) > 2) {
                board[r][c] = Wall;
            }
        }
    }
}

bool DiamondXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    if (sym == ' ' || sym == Wall) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ' || board[x][y] == Wall) {
        return false;
    }

    board[x][y] = ' ';
    --n_moves;
    return true;
}

int DiamondXOBoard::count_marks(char symbol) const {
    int count = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                ++count;
            }
        }
    }
    return count;
}

bool DiamondXOBoard::has_line(char symbol, int length, int direction) const {
    const int dr = DIRECTIONS[direction][0];
    const int dc = DIRECTIONS[direction][1];

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            bool all_owned = true;

            for (int k = 0; k < length && all_owned; ++k) {
                int rr = r + k * dr;
                int cc = c + k * dc;
                all_owned = in_bounds(rr, cc) && board[rr][cc] == symbol;
            }

            if (all_owned) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    if (count_marks(s) < MIN_MARKS_TO_WIN) {
        return false;
    }

    for (int four_dir = 0; four_dir < 4; ++four_dir) {
        if (!has_line(s, 4, four_dir)) {
            continue;
        }

        for (int three_dir = 0; three_dir < 4; ++three_dir) {
            if (three_dir != four_dir && has_line(s, 3, three_dir)) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == Cells && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondXOBoard::clone() const {
    return std::make_unique<DiamondXOBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(Cells - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> DiamondXOBoard::get_display_matrix() const {
    auto matrix = board;
    for (auto& row : matrix)
        for (char& ch : row)
            if (ch == Wall)
                ch = ' ';
    return matrix;
}

// ==================== DiamondXOPlayer ====================

DiamondXOPlayer::DiamondXOPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
      self_probe(name, symbol, bgf::PlayerType::AI),
      opp_probe("Opponent", (symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char DiamondXOPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

std::uint64_t DiamondXOPlayer::make_key(const bgf::Board<char>& b, bool maximizing) const {
    char opp = opponent_symbol();
    std::uint64_t key = maximizing ? 1 : 0;

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            char ch = b.get_cell(r, c);
            key = key * 3 + (ch == this->symbol ? 1 : (ch == opp ? 2 : 0));
        }
    }
    return key;
}

int DiamondXOPlayer::minimax(bgf::Board<char>& sim_board, bool maximizing) {
    int played = sim_board.get_n_moves();

    if (sim_board.is_win(self_probe)) return 100 - played;
    if (sim_board.is_win(opp_probe))  return played - 100;

    char turn = maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;   // board full: draw

    std::uint64_t key = make_key(sim_board, maximizing);
    auto cached = cache.find(key);
    if (cached != cache.end()) {
        return cached->second;
    }

    int best = maximizing ? INT_MIN : INT_MAX;

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, !maximizing);
        sim_board.undo_move(move);

        best = maximizing ? std::max(best, score) : std::min(best, score);
    }

    cache[key] = best;
    return best;
}

std::optional<bgf::Move<char>> DiamondXOPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = INT_MIN;
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    if (best_moves.empty()) return std::nullopt;

    std::uniform_int_distribution<size_t> dist(0, best_moves.size() - 1);
    return best_moves[dist(rng())];
}

// ==================== DiamondXOConsoleUI ====================

DiamondXOConsoleUI::DiamondXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondXOConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    // Column numbers
    std::cout << "\n    ";
    for (int c = 0; c < 5; ++c) {
        std::cout << "  " << c << " ";
    }
    std::cout << "\n";

    for (int r = 0; r < 5; ++r) {
        int offset = std::abs(r - 2);

        std::cout << " " << r << "  " << std::string(offset * 4, ' ');
        for (int c = offset; c <= 4 - offset; ++c) {
            std::cout << "| " << matrix[r][c] << " ";
        }
        std::cout << "|\n";
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondXOPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row and column between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}