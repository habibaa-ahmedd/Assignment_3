#include "BoardGame_Framework.h"
#include "Memory.h"
#include "4x4.h"
#include "Pyramid.h"
#include "Numerical.h"
#include "SUS_Game.h"
#include "Four_in_a_row.h"
#include "Infinity.h"
#include "Diamond.h"
#include "5x5.h"
#include "word.h"
#include "Misere.h"
#include <iostream>
#include <limits>

void play_memory_xo() {
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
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

void play_diamond() {
    auto ui = std::make_shared<DiamondXOConsoleUI>();
    auto board = std::make_shared<DiamondXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_5x5() {
    auto ui = std::make_shared<XO5x5ConsoleUI>();
    auto board = std::make_shared<XO5x5Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word() {
    auto ui = std::make_shared<XOWordConsoleUI>();
    auto board = std::make_shared<XOWordBoard>("dictionary.txt");
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<XOMisereConsoleUI>();
    auto board = std::make_shared<XOMisereBoard>();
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
            << "2. 4x4 X-O\n"
            << "3. Pyramid X-O\n"
            << "4. Numerical X-O\n"
            << "5. SUS\n"
            << "6. Four in a Row\n"
            << "7. Infinity Tic-Tac-Toe\n"
            << "8. Diamond X-O\n"
            << "9. 5x5 X-O\n"
            << "10. Word X-O\n"
            << "11. Misere X-O\n"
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
            play_4x4();
            break;
        case 3:
            play_pyramid();
            break;
        case 4:
            play_numerical();
            break;
        case 5:
            play_sus();
            break;
        case 6:
            play_four_in_a_row();
            break;
        case 7:
            play_infinity();
            break;
        case 8:
            play_diamond();
            break;
        case 9:
            play_5x5();
            break;
        case 10:
            play_word();
            break;
        case 11:
            play_misere();
            break;    
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
