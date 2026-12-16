#pragma once
#include "GridGameScreen.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "Four_in_a_row.h"
#include "5x5.h"
#include "word.h"
#include "Misere.h"
#include "4x4.h"
#include "Numerical.h"
#include "Memory.h"
#include "Infinity.h"
#include "Diamond.h"
#include "XOScreen.h"

inline std::unique_ptr<Screen> MakeSUSScreen(){
 return std::make_unique<GridGameScreen<char,bgf::SUSBoard,bgf::SmartPlayer>>(L"SUS",3,3,0,'S','U',[]{return std::make_shared<bgf::SUSBoard>();},Color(255,255,78,160),Color(255,160,80,255));
}
inline std::unique_ptr<Screen> MakeFourScreen(){
 return std::make_unique<GridGameScreen<char,FourInARowBoard,FourInARowAIPlayer>>(L"Four in a Row",6,7,1,'X','O',[]{return std::make_shared<FourInARowBoard>();},Color(255,255,196,0),Color(255,255,80,80));
}
inline std::unique_ptr<Screen> Make5x5Screen(){
 return std::make_unique<GridGameScreen<char,XO5x5Board,XO5x5MinimaxPlayer>>(L"5 x 5 Tic-Tac-Toe",5,5,0,'X','O',[]{return std::make_shared<XO5x5Board>();},Color(255,0,230,150),Color(255,0,160,200));
}
inline std::unique_ptr<Screen> MakeWordScreen(){
 return std::make_unique<GridGameScreen<char,XOWordBoard,XOWordSmartPlayer>>(L"Word Tic-Tac-Toe",3,3,3,'X','O',[]{return std::make_shared<XOWordBoard>("dic.txt");},Color(255,255,140,0),Color(255,255,70,110));
}
inline std::unique_ptr<Screen> MakeMisereScreen(){
 return std::make_unique<GridGameScreen<char,XOMisereBoard,XOMisereMinimaxPlayer>>(L"Misere Tic-Tac-Toe",3,3,0,'X','O',[]{return std::make_shared<XOMisereBoard>();},Color(255,230,70,255),Color(255,60,200,255));
}
inline std::unique_ptr<Screen> Make4x4Screen(){
 return std::make_unique<GridGameScreen<char,XO4x4Board,XO4x4Player>>(L"4 x 4 Tic-Tac-Toe",4,4,2,'X','O',[]{return std::make_shared<XO4x4Board>();},Color(255,0,230,150),Color(255,0,160,200));
}
inline std::unique_ptr<Screen> MakeNumericalScreen(){
 return std::make_unique<GridGameScreen<int,NumericalXOBoard,NumericalXOPlayer>>(L"Numerical Tic-Tac-Toe",3,3,4,1,2,[]{return std::make_shared<NumericalXOBoard>();},Color(255,140,100,255),Color(255,60,130,255));
}
inline std::unique_ptr<Screen> MakeMemoryScreen(){
 return std::make_unique<GridGameScreen<char,MemoryXOBoard,MemoryXOPlayer>>(L"Memory Tic-Tac-Toe",3,3,0,'X','O',[]{return std::make_shared<MemoryXOBoard>();},Color(255,170,230,60),Color(255,30,190,120));
}
inline std::unique_ptr<Screen> MakeInfinityScreen(){
 return std::make_unique<GridGameScreen<char,InfinityTicTacToeBoard,InfinityTicTacToeAIPlayer>>(L"Infinity Tic-Tac-Toe",3,3,0,'X','O',[]{return std::make_shared<InfinityTicTacToeBoard>();},Color(255,230,70,255),Color(255,60,200,255));
}
inline std::unique_ptr<Screen> MakeDiamondScreen(){
 return std::make_unique<GridGameScreen<char,DiamondXOBoard,DiamondXOPlayer>>(L"Diamond Tic-Tac-Toe",5,5,5,'X','O',[]{return std::make_shared<DiamondXOBoard>();},Color(255,255,80,160),Color(255,140,90,255));
}
