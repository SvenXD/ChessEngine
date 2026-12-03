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
| `MoveGen/` | Pseudo-legal move generation |
| `MakeMove/` | Applying and undoing moves |
| `Eval/` | Material and piece-square evaluation |
| `Search/` | Negamax search, transposition table, and parallel workers |
| `Board/` | Utils for the position and move representation |
| `UCI/` | UCI command and position parsing |
| `LichessCommunicator/` | Lichess API requests and game streaming |
| `Players/` | Player interface, human input, and Lichess game control |
| `Game/` | Game state, legal move application, and undo/history |
| `Serialization/` | Binary transposition-table save/load |
| `benchmarks/` | 1/2/4-thread Lazy SMP timing utility |
| `Exceptions/` | Chess and API exception types |
| `Utils/` | Shared chess types, bitboard utilities, and `FixedList<T, N>` |
| `Apps/` | Standalone executable entry points |

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- Thread support
- Raylib in `C:/raylib/raylib/src`
- `curl` available on `PATH` when using the Lichess communicator

## Build

Run these commands from the repository root:

```powershell
cmake -S . -B build
cmake --build build
```

The build creates `chess_gui`, `chess_uci`, `perft`, and `lazy_smp_benchmark`. It copies `assets/` beside the GUI executable so its relative asset paths work from the build output directory.


## Implementation notes

`FixedList<T, N>` is an array with a count of how many values have been added. `pushBack` puts a value into the next array slot; it reports a full list by throwing `std::length_error`. Move generation writes moves directly into a `FixedList<Move, 256>`, so it does not need a separate vector or per-generator template functions.

`Position == Position` compares Zobrist hashes of the board and rule state, excluding move counters so that repeated positions can be detected.

The local GUI sends human moves through `HumanPlayer` and `GameManager`. Game saving is not implemented. The GUI and UCI apps load `transposition_table.bin` at startup and write it when they exit. The file contains only the transposition table's entries and is saved in the app's working directory.

The GUI calls `LichessPlayer` for challenge and stream operations. `LichessPlayer` forwards them to `LichessCommunicator`, which retains the existing HTTP and stream implementation.

The UCI executable can be launched as `chess_uci` and accepts standard UCI commands on stdin.

## UCI module

The `UCI/` module provides the UCI loop and parsing for `uci`, `isready`, `ucinewgame`, `position`, `go`, and `quit` commands. Position setup accepts `startpos` or a FEN followed by coordinate moves.
