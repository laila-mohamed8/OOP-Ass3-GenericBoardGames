# Board Games Suite

A C++ and Qt6 desktop application that brings together **11 different board games** in one interactive suite. The project uses a custom, reusable board game framework and a modern graphical user interface built with Qt6 Widgets.

## Overview

The Board Games Suite is developed using **C++17/20** and a custom board game framework designed to support different game rules, player types, and gameplay mechanics.

The framework is built around four main components:

- **Board:** Manages the game board and implements game-specific rules.
- **Player:** Represents players and their gameplay behavior.
- **ConsoleUI:** Provides the console-based user interface.
- **GameEngine:** Controls the game flow, turns, and interactions between components.

The project also includes a **Qt6 Widgets GUI** that provides a unified graphical experience for selecting, configuring, and playing the available games.

### Supported Player Types

- **Human Player:** Makes moves manually through the interface.
- **Random Bot:** Selects valid moves randomly.
- **AI / Minimax Player:** Uses game-specific artificial intelligence strategies where supported.

## Games Included

The suite currently includes 11 games with different board layouts, rules, and winning conditions.

| # | Game | Description |
|---|------|-------------|
| 1 | **Infinity X-O** | A dynamic 3×3 board where older marks gradually fade away as new moves are played. |
| 2 | **Numerical Tic-Tac-Toe** | Players use odd numbers (1–9) and even numbers (2–8). The goal is to form a line whose numbers sum to 15. |
| 3 | **Four-by-Four X-O** | A 4×4 sliding game where players move their pieces to adjacent empty cells to align three pieces. |
| 4 | **Pyramid X-O** | A pyramid-shaped board where players aim to align three marks in a row, column, or diagonal. |
| 5 | **SUS** | Player 1 uses 'S' and Player 2 uses 'U'. Players score points by forming S-U-S sequences. The highest score after nine moves wins. |
| 6 | **Four-in-a-Row** | A Connect Four-style game where players drop pieces into columns and try to connect four marks. |
| 7 | **Word Tic-Tac-Toe** | Players place letters from A to Z on a 3×3 board to form a valid three-letter word using `dic.txt`. |
| 8 | **Memory Tic-Tac-Toe** | Marks are hidden as '?' during gameplay and revealed at the end of the match. |
| 9 | **5×5 X-O** | A 5×5 game played over 24 moves, where the player with the most three-in-a-row sequences wins. |
| 10 | **Misere Tic-Tac-Toe** | A reverse version of Tic-Tac-Toe: forming three marks in a row causes the player to lose. |
| 11 | **Diamond Tic-Tac-Toe** | A 7×7 diamond-shaped grid with 25 playable cells. Players must form both a line of three and a line of four in different directions to win. |

## GUI & Gameplay Features

The graphical interface is developed using **Qt6 Widgets**, with a dark plum, peach, and mint color theme.

### Main Menu & Game Selection
- Card-based interface for a clean and organized layout.
- Two-column game selection grid.
- Easy navigation between the available games.

### Match Setup
- Custom player names.
- Player mode selection (Human, Random Bot, or AI where supported).
- Swap P1 / P2 button to switch player positions.

### Game Screen
- Turn status display.
- Move counter.
- SUS score tracker.
- Last-move highlighting.
- Piece selection and valid-move highlighting for sliding games.
- Rules modal for viewing game instructions.
- Restart Match button.
- Back to Menu button.

## Project Structure

The project follows a modular structure that separates the game framework, individual game implementations, and graphical interface.

```text
Board-Games-Suite/
│
├── Framework/
│   ├── BoardGame_Framework.h
│   ├── Board.h
│   ├── Player.h
│   ├── ConsoleUI.h
│   └── GameEngine.h
│
├── Games/
│   ├── InfinityXO/
│   ├── NumericalTicTacToe/
│   ├── FourByFourXO/
│   ├── PyramidXO/
│   ├── SUS/
│   ├── FourInARow/
│   ├── WordTicTacToe/
│   ├── MemoryTicTacToe/
│   ├── FiveByFiveXO/
│   ├── MisereTicTacToe/
│   └── DiamondTicTacToe/
│
├── GUI/
│   ├── gui_main.cpp
│   └── GameScreen.h
│
├── dic.txt
├── CMakeLists.txt
└── README.md
```

*Note: The directory names above illustrate the suggested organization. Actual filenames and locations may vary depending on the project implementation.*

## Build & Run Instructions

### Prerequisites

Make sure the following tools are installed:

- A C++ compiler supporting C++17 or C++20.
- [CMake](https://cmake.org/) (3.16 or later recommended).
- [Qt6](https://www.qt.io/) with the Widgets module.
- [Qt Creator](https://www.qt.io/product/development-tools) (optional, recommended for development).

### Option 1: Using Qt Creator

1. Open **Qt Creator**.
2. Select **File → Open File or Project**.
3. Locate and open the project's `CMakeLists.txt`.
4. Configure the project using a Qt6 kit.
5. Build the project.
6. Run the application.

### Option 2: Using CMake from the Terminal

From the project's root directory, run:

```bash
cmake -S . -B build
cmake --build build
```

Then launch the generated executable from the build directory.

The exact executable location depends on the operating system and build configuration.

### Qt6 Configuration

The project must link against the Qt6 Widgets module.

A typical CMake configuration includes:

```cmake
find_package(Qt6 REQUIRED COMPONENTS Widgets)

target_link_libraries(BoardGamesSuite PRIVATE Qt6::Widgets)
```

Make sure the target name matches the executable defined in your `CMakeLists.txt`.

## Notes

- **Dictionary File:** Word Tic-Tac-Toe requires a file named `dic.txt` in the application's working directory or executable directory. Make sure the file is available when running the game.
- **Player Availability:** Not every game necessarily supports every player type. Available modes depend on each game's implementation.
- **Game Rules:** Each game has its own board representation, valid-move rules, and winning conditions.
- **Framework Design:** The custom framework promotes code reuse, modularity, and separation between game logic and user interface.
- **GUI Architecture:** The Qt6 interface communicates with the game engine to process player moves and update the displayed game state.

---

**Built with C++, CMake, and Qt6 Widgets.**
