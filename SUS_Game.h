
#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bgf {

class SUSBoard : public Board<char> {

private:

    int scoreS;
    int scoreU;

    std::array<bool, 8> counted;

    int count_new_sus(int x, int y, char symbol);

public:

    SUSBoard();

    bool update_board(const Move<char>& move) override;

    bool is_win(const Player<char>& player) const override;

    bool is_lose(const Player<char>& player) const override;

    bool is_draw(const Player<char>& player) const override;

    bool undo_move(const Move<char>& move) override;

    std::unique_ptr<Board<char>> clone() const override;

    std::vector<Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};


class SmartPlayer : public Player<char> {

public:

    SmartPlayer(const std::string& name, char symbol);

    std::optional<Move<char>> choose_move() override;

};


class SUSConsoleUI : public ConsoleUI<char> {

public:

    SUSConsoleUI();

    std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;

    std::optional<Move<char>> get_human_move(
        const Player<char>& player
    ) override;

};

}
