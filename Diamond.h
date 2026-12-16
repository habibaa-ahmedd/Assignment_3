#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// ==================== DiamondXOBoard ====================

class DiamondXOBoard : public bgf::Board<char> {
public:
    static constexpr char Wall = '#';   
    static constexpr int  Cells = 13;   

    DiamondXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;

private:
    int  count_marks(char symbol) const;
    bool has_line(char symbol, int length, int direction) const;
};

// ==================== DiamondXOPlayer ====================

class DiamondXOPlayer : public bgf::Player<char> {
public:
    DiamondXOPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;

private:
    char opponent_symbol() const;
    std::uint64_t make_key(const bgf::Board<char>& board, bool maximizing) const;
    int minimax(bgf::Board<char>& sim_board, bool maximizing);

    bgf::Player<char> self_probe;   
    bgf::Player<char> opp_probe;
    std::unordered_map<std::uint64_t, int> cache;   
};

// ==================== DiamondXOConsoleUI ====================

class DiamondXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondXOConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};