# 🎮 OOP-Ass3-GenericBoardGames

A C++17 Board Games Suite featuring **11 different games**, a reusable board game framework, and a graphical desktop interface built with **Qt 6 Widgets**.

---

## 📌 Overview

This project brings together eleven board games with different board layouts, rules, and winning conditions.

It is built around a custom, template-based framework that separates game logic, player behavior, and user interface responsibilities.

The framework is organized around four core components:

- **Board:** Represents the game board and defines game-specific rules.
- **Player:** Represents a player and provides the interface for choosing moves.
- **ConsoleUI:** Handles console-based interaction.
- **GameEngine:** Manages turns, submits moves, and checks win, loss, and draw conditions.

The project includes both a console entry point (`main.cpp`) and a graphical application built with Qt 6 (`gui_main.cpp`).

## 🕹️ Games Included

The suite currently includes **11 games**:

| # | Game | Description |
|---|---|---|
| 1 | **Infinity X-O** | A dynamic 3×3 game where older marks gradually disappear as new moves are played. |
| 2 | **Numerical Tic-Tac-Toe** | Players use odd numbers (1, 3, 5, 7, 9) and even numbers (2, 4, 6, 8) to form a line that sums to 15. |
| 3 | **Four-by-Four X-O** | A 4×4 sliding game where players move pieces to adjacent empty cells to align three marks. |
| 4 | **Pyramid X-O** | A pyramid-shaped board where players try to align three marks in a row, column, or diagonal. |
| 5 | **SUS** | Player 1 uses 'S' and Player 2 uses 'U'. Players score points by forming S-U-S sequences. The highest score after nine moves wins. |
| 6 | **Four-in-a-Row** | A Connect Four-style game where players drop pieces into columns and try to connect four marks. |
| 7 | **Word Tic-Tac-Toe** | Players place letters on a 3×3 board to form valid three-letter words using a dictionary file. |
| 8 | **Memory Tic-Tac-Toe** | Marks appear as '?' during gameplay and are revealed at the end of the match. |
| 9 | **5×5 X-O** | A 5×5 game played over 24 moves. The player with the most three-in-a-row sequences wins. |
| 10 | **Misere Tic-Tac-Toe** | A reverse version of Tic-Tac-Toe: forming three marks in a line causes the player to lose. |
| 11 | **Diamond Tic-Tac-Toe** | A 7×7 diamond-shaped grid with 25 playable cells. Players must form both a line of three and a line of four in different directions to win. |

## ✨ GUI & Gameplay Features

The graphical interface is developed using **Qt 6 Widgets**, providing a unified experience for selecting, configuring, and playing the games.

### 🎨 Visual Design
- Dark plum, peach, and mint color theme.
- Card-based interface.
- Two-column game selection grid.
- Clean and organized layout.

### ⚙️ Match Setup
- Custom names for both players.
- Player mode selection.
- Swap P1 / P2 button to exchange player positions and settings.

### 🎯 In-Game Features
- Current turn status.
- Move counter.
- SUS score tracker.
- Last-move highlighting.
- Piece selection and valid-move highlighting for sliding games.
- Rules modal for viewing game instructions.
- Restart Match button.
- Back to Menu button.

### 🤖 Player Types

The project supports different player types depending on the game:

- **Human Player:** Makes moves manually.
- **Random Bot:** Selects valid moves randomly.
- **AI / Minimax Player:** Uses game-specific artificial intelligence strategies where supported.

## 🏗️ Project Structure

The repository follows a modular structure that separates the framework, game implementations, and graphical interface.

```text
OOP-Ass3-GenericBoardGames/
│
├── BoardGame_Framework.h
├── CMakeLists.txt
├── gui_main.cpp
├── GameScreen.h
├── main.cpp
├── dic.txt
│
├── DiamondXO_Game.h
├── DiamondXO_Game.cpp
├── InfinityXO_Game.h
├── InfinityXO_Game.cpp
├── MemoryXO_Game.h
├── MemoryXO_Game.cpp
├── MisereXO_Game.h
├── MisereXO_Game.cpp
├── WordXO_Game.h
├── WordXO_Game.cpp
├── XO5x5_Game.h
├── XO5x5_Game.cpp
│
├── FourByFourBoard.H
├── FourByFourUI.H
├── FourInARow_Game.h
├── NumericalBoard_update.h
├── NumericalUI.h
├── PyramidBoard.H
├── PyramidUI.H
└── SUS_Game.h
```

### 📂 Key Files

- **`BoardGame_Framework.h`** — Contains the shared board game framework and game engine.
- **`gui_main.cpp`** — Qt application entry point.
- **`GameScreen.h`** — Handles the graphical game screen.
- **`main.cpp`** — Console application entry point.
- **`CMakeLists.txt`** — CMake build configuration.
- **`dic.txt`** — Dictionary file used by Word Tic-Tac-Toe.

## 🚀 Build & Run Instructions

### Requirements

Make sure the following tools are installed:

- C++17-compatible compiler.
- CMake 3.16 or later.
- Qt 6 with Widgets and Concurrent modules.
- Qt Creator (recommended).

### Option 1: Using Qt Creator

1. Open Qt Creator.
2. Select **File → Open File or Project**.
3. Locate and open the project's `CMakeLists.txt`.
4. Configure the project using a Qt 6 kit.
5. Build the project.
6. Run the `BoardGamesGui` target.

### Option 2: Using CMake from the Terminal

Open a terminal in the project directory and run:

```bash
cmake -S . -B build
cmake --build build
```

Then run the generated `BoardGamesGui` executable from the build directory.

The exact executable location depends on the operating system and build configuration.

## 📝 Notes

- **Dictionary File:** Word Tic-Tac-Toe requires `dic.txt` in the application's working or executable directory.
- **GUI Build:** The current CMake configuration builds the Qt GUI application using `gui_main.cpp`.
- **Console Version:** `main.cpp` is the separate console application entry point.
- **Qt Modules:** The GUI target uses Qt 6 Widgets and Qt 6 Concurrent.
- **Player Modes:** Available player types depend on each game's implementation. Numerical Tic-Tac-Toe currently supports Human and Random Bot modes.
- **Framework Design:** The custom framework promotes code reuse, modularity, and separation between game logic and user interface.

---

<p align="center">
  <b>Built with C++17, CMake, and Qt 6 Widgets.</b>
  <br>
  OOP Assignment 3
</p>
