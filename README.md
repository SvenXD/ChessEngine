# Bitboard Chess Engine

A C++17 chess engine built around bitboards, with move generation, position evaluation, alpha-beta search, a UCI module, and a Lichess communication module.

## Features

- 64-bit bitboards for piece placement and occupancy.
- FEN position setup and coordinate-notation move parsing.
- Move generation for standard chess moves, including castling, en passant, and promotions.
- Make/unmake support for searching move sequences.
- Material and piece-square-table evaluation with middlegame/endgame weighting.
- Negamax search with alpha-beta pruning, a transposition table, Zobrist position keys, and parallel workers.
- Lichess challenge acceptance, game streaming, and move submission through the `curl` command-line tool.

## Project layout

| Directory or file | Contents |
| --- | --- |
| `Attacks/` | Precomputed pawn, knight, and king attacks; sliding-piece attacks |
| `Board/` | Position representation, FEN parsing, check detection, and move encoding |
| `MoveGen/` | Pseudo-legal move generation |
| `MakeMove/` | Applying and undoing moves |
| `Eval/` | Material and piece-square evaluation |
| `Search/` | Search implementations, transposition table, and Zobrist hashing |
| `UCI/` | UCI command and position parsing |
| `LichessCommunicator/` | Lichess API requests and game streaming |
| `Exceptions/` | Chess and API exception types |
| `Utils/` | Shared chess types and bitboard utilities |
| `maintest.cpp` | Interactive Lichess test executable entry point |

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- Thread support
- `curl` available on `PATH` when using the Lichess communicator

## Build

Run these commands from the repository root:

```powershell
cmake -S . -B build
cmake --build build --target maintest
```

The executable is named `maintest`. Its output directory depends on the selected CMake generator. For a single-configuration generator, it is typically `build/maintest.exe` on Windows or `build/maintest` on Linux.

## Run the Lichess test program

Set the `token` and `bn` values in `maintest.cpp` for the Lichess bot account, build the `maintest` target, and run the resulting executable.

The program prompts for:

1. A challenge ID to accept, or `skip`.
2. An eight-character game ID to stream, or `skip`.

While streaming, the communicator identifies the bot's side from the game data, rebuilds the position from the move list, searches to depth 6 with four workers, and submits the selected move. API calls require network access and a valid Lichess token. Keep the token private and do not commit it to the repository.

## UCI module

The `UCI/` module provides the UCI loop and parsing for `uci`, `isready`, `ucinewgame`, `position`, `go`, and `quit` commands. Position setup accepts `startpos` or a FEN followed by coordinate moves.
