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
| `Players/` | Player interface, human input, and Lichess game control |
| `Game/` | Game state, legal move application, and undo/history |
| `Serialization/` | Binary game-save interface (format and implementation pending) |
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

`foundation_tests` is a small check of the starter pieces: it checks the fixed list's capacity, human move handoff, board display and lookup, and a legal move/undo through `GameManager`. It is not a full chess rules test; perft checks move generation separately.

`FixedList<T, N>` uses an array for its storage and adds a count of how many slots are filled. It is not different from an array in how it stores moves; it saves callers from separately managing the array and its count. `pushBack` adds one item and returns `false` if all `N` slots are already used. The planned use is `FixedList<Move, 256>` in move generation: it can hold the generated moves without `std::vector` allocating more storage while searching. Move generation still uses `std::vector` today, so this benefit starts only after that integration.

Planned implementation order:

1. Connect the GUI's human move input to `HumanPlayer`, then have `GameManager` request and validate moves from the selected `Player`.
2. Have the GUI call `LichessPlayer`; it forwards challenge and game requests to `LichessCommunicator`. The communicator remains responsible for its existing Lichess communication and game-stream flow.
3. Implement a versioned binary save format for the starting position and move history, and reject malformed files with `ChessFileException`.

The binary serializer currently defines the data/API shape only; the file format and implementation remain to be done.

The UCI executable can be launched as `chess_uci` and accepts standard UCI commands on stdin.

## UCI module

The `UCI/` module provides the UCI loop and parsing for `uci`, `isready`, `ucinewgame`, `position`, `go`, and `quit` commands. Position setup accepts `startpos` or a FEN followed by coordinate moves.
