
#include "BoardGame_Framework.h"
#include "Memory.h"
#include "Ultimate.h"
#include "4x4.h"
#include "Pyramid.h"
#include "Numerical.h"
#include "SUS_Game.h"
#include "Four_in_a_row.h"
#include "Infinity.h"
#include <iostream>
#include <limits>

void play_memory_xo() {
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_ultimate_xo() {
    auto ui = std::make_shared<UTTTConsoleUI>();
    auto board = std::make_shared<UTTTBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_4x4() {
    auto ui = std::make_shared<XO4x4ConsoleUI>();
    auto board = std::make_shared<XO4x4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = std::make_shared<PyramidXOConsoleUI>();
    auto board = std::make_shared<PyramidXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = std::make_shared<NumericalXOConsoleUI>();
    auto board = std::make_shared<NumericalXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<bgf::SUSConsoleUI>();
    auto board = std::make_shared<bgf::SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = std::make_shared<InfinityTicTacToeConsoleUI>();
    auto board = std::make_shared<InfinityTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory X-O\n"
            << "2. Ultimate X-O\n"
            << "3. 4x4 X-O\n"
            << "4. Pyramid X-O\n"
            << "5. Numerical X-O\n"
            << "6. SUS\n"
            << "7. Four in a Row\n"
            << "8. Infinity Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_memory_xo();
            break;
        case 2:
            play_ultimate_xo();
            break;
        case 3:
            play_4x4();
            break;
        case 4:
            play_pyramid();
            break;
        case 5:
            play_numerical();
            break;
        case 6:
            play_sus();
            break;
        case 7:
            play_four_in_a_row();
            break;
        case 8:
            play_infinity();
            break;    
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
