#include "Numerical.h"
#include <algorithm>
#include <climits>
#include <iostream>
#include <limits>
#include <random>


namespace {
    constexpr int LINES[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };

    std::mt19937& rng() {
        static std::mt19937 gen{ std::random_device{}() };
        return gen;
    }
}


// ==================== NumericalXOBoard ====================

NumericalXOBoard::NumericalXOBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalXOBoard::is_used(int number) const {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == number) {
                return true;
            }
        }
    }
    return false;
}

bool NumericalXOBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (num < 1 || num > 9) {
        return false;
    }

    if (is_used(num)) {
        return false;
    }

    board[x][y] = num;
    ++n_moves;
    return true;
}

bool NumericalXOBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalXOBoard::line_sum_is_15() const {
    for (const auto& line : LINES) {
        int a = board[line[0] / 3][line[0] % 3];
        int b = board[line[1] / 3][line[1] % 3];
        int c = board[line[2] / 3][line[2] % 3];

        if (a != BLANK && b != BLANK && c != BLANK && a + b + c == 15) {
            return true;
        }
    }
    return false;
}

bool NumericalXOBoard::is_win(const bgf::Player<int>& player) const {
    bool player_is_even = (player.get_symbol() % 2 == 0);
    bool last_move_is_even = (n_moves % 2 == 0);
    if (player_is_even != last_move_is_even) {
        return false;
    }
    return line_sum_is_15();
}

bool NumericalXOBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalXOBoard::clone() const {
    return std::make_unique<NumericalXOBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalXOBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    for (int num = 1; num <= 9; ++num) {
        if (num % 2 != symbol % 2) continue;
        if (is_used(num)) continue;

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}

// ==================== NumericalXOPlayer ====================

NumericalXOPlayer::NumericalXOPlayer(std::string name, int symbol)
    : bgf::Player<int>(name, symbol, bgf::PlayerType::AI),
      self_probe(name, symbol, bgf::PlayerType::AI),
      opp_probe("Opponent", (symbol % 2 == 0) ? 1 : 2, bgf::PlayerType::HUMAN) {
}

int NumericalXOPlayer::opponent_symbol() const {
    return (this->symbol % 2 == 0) ? 1 : 2;
}

int NumericalXOPlayer::minimax(bgf::Board<int>& sim_board, int depth, int alpha, int beta,
                               bool maximizing) const {
    if (sim_board.is_win(self_probe))  return 10 - depth;
    if (sim_board.is_win(opp_probe))   return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    int turn = maximizing ? this->symbol : opponent_symbol();
    int best = maximizing ? INT_MIN : INT_MAX;

    for (const auto& move : sim_board.get_valid_moves(turn)) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, alpha, beta, !maximizing);
        sim_board.undo_move(move);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<int>> NumericalXOPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    if (board->get_n_moves() == 0) {
        std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
        return candidates[dist(rng())];
    }

    int best_score = INT_MIN;
    std::vector<bgf::Move<int>> best_moves;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, INT_MIN, INT_MAX, false);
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

// ==================== NumericalXOConsoleUI ====================

NumericalXOConsoleUI::NumericalXOConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

void NumericalXOConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& m) const {
    std::cout << "\n     0   1   2\n   -------------\n";
    for (int i = 0; i < 3; ++i) {
        std::cout << " " << i << " |";
        for (int j = 0; j < 3; ++j) {
            if (m[i][j] == 0) std::cout << "   |";
            else std::cout << " " << m[i][j] << " |";
        }
        std::cout << "\n   -------------\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalXOPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 1),
        create_player("Player 2", 2)
    };
}

std::optional<bgf::Move<int>> NumericalXOConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    std::cout << "\n" << player.get_name() << ", your available numbers:";
    const bgf::Board<int>* board = player.get_board_ptr();
    for (int n = 1; n <= 9; ++n) {
        if (n % 2 != player.get_symbol() % 2) continue;

        bool used = false;
        if (board) {
            for (int i = 0; i < 3 && !used; ++i)
                for (int j = 0; j < 3; ++j)
                    if (board->get_cell(i, j) == n) { used = true; break; }
        }
        if (!used) std::cout << ' ' << n;
    }
    std::cout << "\nEnter row col number: ";

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Row (0-2), col (0-2), number (1-9): ";
    }

    return bgf::Move<int>(x, y, num);
}