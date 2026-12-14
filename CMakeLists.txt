cmake_minimum_required(VERSION 3.20)
project(Games_PROJECT)

set(CMAKE_CXX_STANDARD 17)

include_directories(.)

add_executable(Games_PROJECT
        BoardGame_FrameWork.h
        MemoryBoard.cpp
        MemoryBoard.h
        MemoryConsoleUI.cpp
        MemoryConsoleUI.h
        NumericalBoard.cpp
        NumericalBoard.h
        XO_Game.cpp
        XO_Game.h
        NumericalBoardConsoleUI.h
        NumericalBoardConsoleUI.cpp
        main.cpp
        MisereBoard.h
        MisereBoard.cpp
        MisereConsoleUI.h
        MisereConsoleUI.cpp
        MisereSmartAI.h
        MisereSmartAI.cpp
        FourInARow.cpp
        FourInARow.h
        InfinityBoard.cpp
        InfinityBoard.h
        SUS.cpp
        SUS.h
        DiamondBoard.h
        DiamondBoard.cpp
        DiamondSmartAI.h
        DiamondSmartAI.cpp
        DiamondConsoleUI.h
        DiamondConsoleUI.cpp
)
