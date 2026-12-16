cmake_minimum_required(VERSION 3.20)
project(BoardGamesGUI)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(BoardGamesGUI WIN32
        GameGUI.cpp
        GameCatalog.cpp
        GameCatalog.h
        BoardGame_FrameWork.h
        DiamondBoard.cpp
        DiamondBoard.h
        FiveByFive_Game.cpp
        FiveByFive_Game.h
        FourByFour_Game.cpp
        FourByFour_Game.h
        FourInARow.cpp
        FourInARow.h
        InfinityBoard.cpp
        InfinityBoard.h
        MemoryBoard.cpp
        MemoryBoard.h
        MisereBoard.cpp
        MisereBoard.h
        NumericalBoard.cpp
        NumericalBoard.h
        Pyramid_Game.cpp
        Pyramid_Game.h
        SUS.cpp
        SUS.h
        Word_Game.cpp
        Word_Game.h
        XO_Game.cpp
        XO_Game.h
)

target_link_libraries(BoardGamesGUI PRIVATE gdi32 user32)

if(EXISTS "${CMAKE_SOURCE_DIR}/dic.txt")
    add_custom_command(TARGET BoardGamesGUI POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/dic.txt"
            "$<TARGET_FILE_DIR:BoardGamesGUI>/dic.txt"
    )
endif()
