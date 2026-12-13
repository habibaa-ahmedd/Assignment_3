#pragma once
 
#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalXOBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    bool line_sum_is_15() const;

public:
    NumericalXOBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    
    bool is_used(int number)const;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

};

class NumericalXOPlayer : public bgf::Player<int> {
private:
    bgf::Player<int> self_probe;
    bgf::Player<int> opp_probe; 
    int opponent_symbol() const;
    int minimax(bgf::Board<int>& sim_board, int depth,int alpha,int beta, bool is_maximizing) const;

public:
    NumericalXOPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalXOConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalXOConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};