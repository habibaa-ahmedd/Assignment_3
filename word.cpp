#include "word.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

// ==================== XOWordBoard ====================

XOWordBoard::XOWordBoard(const std::string& dictionary_path)
    : bgf::Board<char>(3, 3, BLANK) {
    std::ifstream file(dictionary_path);
    if (!file) {
        return;               
    }

    std::string word;
    while (file >> word) {    
        dictionary.insert(word);
    }
    loaded = true;
}

bool XOWordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (!std::isalpha(static_cast<unsigned char>(letter))) {
        return false;         
    }

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    ++n_moves;
    return true;
}

bool XOWordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool XOWordBoard::is_word(char a, char b, char c) const {
    std::string word = { a, b, c };
    return dictionary.count(word) > 0;
}

bool XOWordBoard::has_word() const {
    for (int i = 0; i < 3; ++i) {
        if (is_word(board[i][0], board[i][1], board[i][2]) ||
            is_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return is_word(board[0][0], board[1][1], board[2][2]) ||
        is_word(board[0][2], board[1][1], board[2][0]);
}

bool XOWordBoard::is_win(const bgf::Player<char>& player) const {
    return has_word();
}

bool XOWordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !has_word();
}

std::unique_ptr<bgf::Board<char>> XOWordBoard::clone() const {
    return std::make_unique<XOWordBoard>(*this);
}

std::vector<bgf::Move<char>> XOWordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) continue;

            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                moves.emplace_back(i, j, letter);
            }
        }
    }
    return moves;
}

// ==================== XOWordSmartPlayer ====================

XOWordSmartPlayer::XOWordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> XOWordSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> probe(this->name, this->symbol, bgf::PlayerType::AI);

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        bool wins = sim_board->is_win(probe);
        sim_board->undo_move(move);

        if (wins) return move;
    }

    for (const auto& move : candidates) {
        sim_board->update_board(move);

        bool opponent_can_win = false;
        for (const auto& reply : sim_board->get_valid_moves(this->symbol)) {
            sim_board->update_board(reply);
            if (sim_board->is_win(probe)) opponent_can_win = true;
            sim_board->undo_move(reply);

            if (opponent_can_win) break;
        }

        sim_board->undo_move(move);

        if (!opponent_can_win) return move;
    }

    return candidates[0];
}

// ==================== XOWordConsoleUI ====================

XOWordConsoleUI::XOWordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XOWordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XOWordSmartPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> XOWordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
              << ", enter row, column (0 to 2) and a letter: ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2) and a letter, e.g. 1 2 A: ";
    }

    return bgf::Move<char>(x, y, letter);
}
