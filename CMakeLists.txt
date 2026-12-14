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
        FourByFour_Game.cpp
        FourByFour_Game.h
        Pyramid_Game.cpp
        Pyramid_Game.h
        FiveByFive_Game.cpp
        FiveByFive_Game.h
        InfinityConsoleUI.cpp
        InfinityConsoleUI.h
        Word_Game.cpp
        Word_Game.h
)
