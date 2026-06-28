# Tic-Tac-Toe — Sliding Variant

A colorful terminal-based Tic-Tac-Toe game with a unique sliding mechanic and 3 AI difficulty levels.

## How It Works

**Sliding mechanic** — each player keeps exactly **3 marks** on the board at a time. When you place a 4th mark, your oldest mark is erased. This creates a continuous cycling game where you're constantly repositioning your marks to try to get 3 in a row.

**Play-until-win** — draws (board full, no winner) auto-reset and play continues. Only a win stops the round.

## Features

- **Player vs Player** — local multiplayer
- **Player vs AI** — 3 difficulty levels:
  - **Easy** — random moves, easy to beat
  - **Medium** — heuristic-based, decent strategy
  - **Hard** — minimax with depth limit, plays very well
- Colorful terminal output (ANSI escape codes)
- Clean scoreboard tracking wins

## Compile & Run

```bash
g++ -std=c++17 -O2 -o tictactoe tictactoe.cpp
./tictactoe
```

Requires a terminal that supports ANSI escape sequences (Windows Terminal, PowerShell, Linux terminal, etc.).

## How to Play

1. Select game mode (PvP or PvAI)
2. If playing AI, choose difficulty and your marker (X or O)
3. Enter a number 1–9 to place your mark
4. After 3 marks, your oldest mark gets erased when you place a new one
5. First to get 3 in a row wins
