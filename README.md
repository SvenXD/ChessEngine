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
| `Search/` | Negamax search, transposition table, and parallel workers |
| `Board/zobrist.*` | Zobrist keys for positions and repetition comparison |
| `UCI/` | UCI command and position parsing |
| `LichessCommunicator/` | Lichess API requests and game streaming |
| `Players/` | Player interface, human input, and Lichess game control |
| `Game/` | Game state, legal move application, and undo/history |
| `Serialization/` | Binary transposition-table save/load |
| `tests/` | Perft regression check for the initial position |
| `benchmarks/` | 1/2/4-thread Lazy SMP timing utility |
| `Exceptions/` | Chess and API exception types |
| `Utils/` | Shared chess types, bitboard utilities, and `FixedList<T, N>` |
| `Apps/` | Standalone executable entry points |

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- Thread support
- `curl` available on `PATH` when using the Lichess communicator

## Build

Run these commands from the repository root:

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The default build creates `chess_uci`, `perft`, and `lazy_smp_benchmark`.
The optional GUI requires a Raylib CMake package:

```powershell
cmake -S . -B build -DCHESS_BUILD_GUI=ON
cmake --build build --target chess_gui
```

Use `-DCHESS_ENABLE_ASAN=ON` to enable AddressSanitizer where supported. The GUI target copies `assets/` beside the executable so its relative asset paths work from the build output directory.

## Validation and timing

`perft` checks the standard starting-position node totals through depth 5:

```powershell
.\build\perft.exe 5
```

`lazy_smp_benchmark [depth]` runs the same initial position with 1, 2, and 4 search threads and prints CSV output. Compare runs on an otherwise idle machine; search timings vary with hardware and system load.

## Work-in-progress foundations

`foundation_tests` checks the fixed list's capacity, human move handoff, board display and lookup, hash-based position equality, legal move/undo through `GameManager`, and transposition-table save/load including rejected invalid files. It is not a full chess rules test; perft checks move generation separately.

`FixedList<T, N>` is an array with a count of how many values have been added. `pushBack` puts a value into the next array slot; it reports a full list by throwing `std::length_error`. Move generation writes moves directly into a `FixedList<Move, 256>`, so it does not need a separate vector or per-generator template functions.

`Position == Position` compares Zobrist hashes of the board and rule state, excluding move counters so that repeated positions can be detected.

The local GUI sends human moves through `HumanPlayer` and `GameManager`. Game saving is not implemented. The GUI and UCI apps load `transposition_table.bin` at startup and write it when they exit. The file contains only the transposition table's entries and is saved in the app's working directory.

The GUI calls `LichessPlayer` for challenge and stream operations. `LichessPlayer` forwards them to `LichessCommunicator`, which retains the existing HTTP and stream implementation.

The UCI executable can be launched as `chess_uci` and accepts standard UCI commands on stdin.

## UCI module

The `UCI/` module provides the UCI loop and parsing for `uci`, `isready`, `ucinewgame`, `position`, `go`, and `quit` commands. Position setup accepts `startpos` or a FEN followed by coordinate moves.
