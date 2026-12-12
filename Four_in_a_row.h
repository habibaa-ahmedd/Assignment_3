#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARowAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;

    bool has_four(const std::vector<std::vector<char>>& position, char symbol) const;

    int evaluate_position(const std::vector<std::vector<char>>& position) const;

    int minimax(
        std::vector<std::vector<char>>& position,
        int depth,
        int alpha,
        int beta,
        bool maximizing
    ) const;

public:
    FourInARowAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player
    ) override;
};
