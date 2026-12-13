#include "4x4.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>

namespace {
    using Cell = std::pair<int, int>;
    using Line = std::array<Cell, 3>;

    const std::vector<Line>& winning_lines() {
        static const std::vector<Line> lines = [] {
            std::vector<Line> result;
            const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    for (const auto& d : dirs) {
                        int end_r = r + 2 * d[0];
                        int end_c = c + 2 * d[1];
                        if (end_r < 0 || end_r > 3 || end_c < 0 || end_c > 3) continue;

                        result.push_back({ Cell{r, c},
                                           Cell{r + d[0], c + d[1]},
                                           Cell{end_r, end_c} });
                    }
                }
            }
            return result;
        }();
        return lines;
    }
}

// ==================== XO4x4Board ====================

XO4x4Board::XO4x4Board()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4] = { 'X', 'O', 'X', 'O' };
    const char bottom[4] = { 'O', 'X', 'O', 'X' };
    for (int i = 0; i < 4; ++i) {
        board[0][i] = top[i];
        board[3][i] = bottom[i];
    }
}

bool XO4x4Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (sym == BLANK) return false;
    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym) return false;                     // must move your own token
    if (board[x][y] != BLANK) return false;                   // destination must be empty
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false; // one step, no diagonal, no jump

    board[x][y] = sym;
    board[fx][fy] = BLANK;
    ++n_moves;
    return true;
}

bool XO4x4Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[x][y] != sym || board[fx][fy] != BLANK) return false;

    board[fx][fy] = sym;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XO4x4Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (const auto& line : winning_lines()) {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s) {
            return true;
        }
    }
    return false;
}


bool XO4x4Board::is_draw(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return !is_win(player) && get_valid_moves(opp).empty();
}

std::unique_ptr<bgf::Board<char>> XO4x4Board::clone() const {
    return std::make_unique<XO4x4Board>(*this);
}

std::vector<bgf::Move<char>> XO4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < columns; ++y) {
            if (board[x][y] != symbol) continue;

            for (int i = 0; i < 4; ++i) {
                int nx = x + dx[i];
                int ny = y + dy[i];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, x, y);
                }
            }
        }
    }
    return moves;
}

// ==================== XO4x4Player ====================


XO4x4Player::XO4x4Player(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char XO4x4Player::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO4x4Player::minimax(bgf::Board<char>& sim_board, int depth, int max_depth,
                         int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe))  return depth - 1000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= max_depth) return evaluate(sim_board);

    char turn = is_maximizing ? this->symbol : opponent_symbol();
    auto moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;

    int best = is_maximizing ? INT_MIN : INT_MAX;
    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, max_depth, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else               { best = std::min(best, score); beta  = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

int XO4x4Player::evaluate(const bgf::Board<char>& b) const {
    char me = this->symbol, opp = opponent_symbol();
    int score = 0;
    for (const auto& line : winning_lines()) {
        int mine = 0, theirs = 0;
        for (const auto& [r, c] : line) {
            char ch = b.get_cell(r, c);
            if (ch == me) ++mine;
            else if (ch == opp) ++theirs;
        }
        if (theirs == 0) score += mine * mine;      
        if (mine == 0)   score -= theirs * theirs;
    }
    return score;
}

std::optional<bgf::Move<char>> XO4x4Player::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, 6, INT_MIN, INT_MAX, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XO4X4ConsoleUI ====================


XO4x4ConsoleUI::XO4x4ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4x4ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XO4x4Player>(name, symbol);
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

std::optional<bgf::Move<char>> XO4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter: from_row from_col to_row to_col (0 to 3): ";

    auto bad = [&]() { return fx < 0 || fx > 3 || fy < 0 || fy > 3 || tx < 0 || tx > 3 || ty < 0 || ty > 3; };

    while (!(std::cin >> fx >> fy >> tx >> ty) || bad()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}