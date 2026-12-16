cmake_minimum_required(VERSION 3.16)
project(BoardGamesGui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

# main.cpp, XO-Windows.cpp and ioccc.c are deliberately NOT listed
add_executable(BoardGamesGui
    gui_main.cpp
    GameScreen.h
    SoundFX.cpp
    InfinityXO_Game.cpp
    XO5x5_Game.cpp
    WordXO_Game.cpp
    MemoryXO_Game.cpp
    MisereXO_Game.cpp
    DiamondXO_Game.cpp
)

# Add the Numerical board's .cpp if it has one
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/NumericalBoard_update.cpp")
    target_sources(BoardGamesGui PRIVATE NumericalBoard_update.cpp)
endif()

target_link_libraries(BoardGamesGui PRIVATE Qt6::Widgets Qt6::Concurrent)
if(WIN32)
    target_link_libraries(BoardGamesGui PRIVATE winmm)  # PlaySound
endif()

# Copy the dictionary next to the .exe
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt")
    add_custom_command(TARGET BoardGamesGui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt" $<TARGET_FILE_DIR:BoardGamesGui>)
endif()

# Copy optional sound recordings next to the .exe
foreach(sound win.wav lose.wav)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${sound}")
        add_custom_command(TARGET BoardGamesGui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${sound}" $<TARGET_FILE_DIR:BoardGamesGui>)
    endif()
endforeach()
