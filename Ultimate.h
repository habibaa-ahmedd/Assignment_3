#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class UTTTBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr char DRAWN = 'D';

    class Record
    {
    public:
        int x, y;
        int prev_next_bx, prev_next_by;
        char prev_sub_winner;
    };

    char sub_winner[3][3];
    int next_bx = -1, next_by = -1;
    std::vector<Record> history;

    bool sub_has_line(int bx, int by, char s) const;
    bool sub_is_full(int bx, int by) const;
    bool main_has_line(char s) const;

public:
    UTTTBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;

    int get_next_bx() const { return next_bx; }
    int get_next_by() const { return next_by; }
};

class UTTTConsoleUI : public bgf::ConsoleUI<char>
{
public:
    UTTTConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>> &matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};