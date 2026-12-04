# Bitboard Chess Engine

A chess engine written in C++17 and built around bitboards. It generates moves (including castling, en passant and promotions), scores positions with material and piece-square tables, and searches with negamax and alpha-beta pruning. The search uses a shared transposition table with Zobrist hashing and several threads working on the same position (Lazy SMP). You can play against it in a Raylib GUI, talk to it through a basic UCI interface, or connect it to Lichess as a bot.

What it doesn't have: quiescence search, move ordering beyond trying the transposition-table move first, saved games, or full UCI compliance. The only thing written to disk is the transposition table.

## What's in it

- 64-bit bitboards for piece placement and occupancy
- FEN setup and coordinate-notation moves (`e2e4`, `e7e8q`)
- Make/unmake so the search can walk the move tree
- Evaluation with material and piece-square tables, blending middlegame and endgame values
- Negamax with alpha-beta, a transposition table, Zobrist keys and parallel workers
- A local GUI and a Lichess screen
- Lichess challenge accepting, game streaming and move sending through `curl`

## Project layout

| Folder | What's in it |
| --- | --- |
| `Attacks/` | Precomputed pawn, knight and king attacks, plus rook/bishop/queen ray attacks |
| `Board/` | `Position`, FEN parsing, move encoding, Zobrist hashing |
| `MoveGen/` | Move generation (pseudo-legal, filtered when moves are made) |
| `MakeMove/` | Making and undoing moves |
| `Eval/` | Material and piece-square evaluation |
| `Search/` | Negamax, transposition table, parallel workers |
| `UCI/` | UCI command loop and position parsing |
| `LichessCommunicator/` | Lichess requests and game streaming |
| `Players/` | Player interface, human input, Lichess player |
| `Game/` | Game state, legal move checks, undo/history |
| `Serialization/` | Saving and loading the transposition table |
| `Gui/` | Raylib screens: menu, local game, Lichess |
| `benchmarks/` | Perft check and the Lazy SMP timing program |
| `Exceptions/` | Exception types |
| `Utils/` | Shared types, bit helpers and `FixedList<T, N>` |
| `Apps/` | Entry point for the UCI executable |
| `assets/` | Board and piece images |

## What you need

- CMake 3.16 or newer
- A C++17 compiler (developed with MinGW/UCRT64)
- Windows, because the Lichess code uses `_popen`/`_pclose`
- Raylib headers and a MinGW-compatible `libraylib.a`
- `curl.exe` on your `PATH`, only if you want to use Lichess

### Raylib

CMake expects the Raylib source folder at `C:/raylib/raylib/src`, and it needs `raylib.h` and `libraylib.a` in there. CMake does not download or build Raylib, so build it first with the same MinGW toolchain you'll use for this project.

If Raylib lives somewhere else, point CMake at it:

```powershell
cmake -G "MinGW Makefiles" -S . -B build -DRAYLIB_SOURCE_DIR="C:/your/path/to/raylib/src"
```

The GUI also links `opengl32`, `gdi32` and `winmm`.

### curl

Windows 10 and 11 normally come with it. You can check with:

```powershell
curl --version
```

## Build

From the repository root:

```powershell
cmake -G "MinGW Makefiles" -S . -B build
cmake --build build --parallel
```

For a clean release build:

```powershell
Remove-Item -Recurse -Force build
cmake -G "MinGW Makefiles" -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

This produces four programs in `build/`:

| Program | What it does |
| --- | --- |
| `chess_gui.exe` | Local play and the Lichess screen |
| `chess_uci.exe` | The engine over UCI |
| `perft.exe` | Checks move generation against known node counts |
| `lazy_smp_benchmark.exe` | Times the search with 1, 2 and 4 threads |

The build also copies `assets/` into `build/assets/`.

## Running the GUI

```powershell
cd build
.\chess_gui.exe
```

The menu has two options:

- **Local play:** you play White against the engine. Drag a piece, or click it and then click the destination. Right-click cancels a selection, and Esc goes back to the menu. Pawns that reach the last rank always promote to a queen.
- **Lichess:** type your API token and the 8-character game or challenge ID (for example `SEgQstcf`, the part after `lichess.org/`). **Accept** accepts the challenge. **Stream** follows the game and plays the engine's moves on its turn.

The bot's account name is hard-coded as `sven_bot`, so the token has to belong to that account.

The engine searches to depth 6 with 4 threads in both local and Lichess play.

## Running UCI

```powershell
.\build\chess_uci.exe
```

Then type commands, for example:

```text
uci
isready
position startpos moves e2e4 e7e5
go depth 5
quit
```

What it understands:

- `uci` answers `Uci active`. It doesn't send a name/author block or any options.
- `isready` answers `readyok`.
- `ucinewgame` goes back to the starting position.
- `position` takes `startpos` or `fen <6-field FEN>`, optionally followed by `moves ...`.
- `go` only reads `depth <n>` and defaults to depth 5. Time controls, `movetime`, `nodes` and `ponder` are ignored, and `go depth 0` isn't accepted.
- It searches with 4 threads and prints `bestmove <move>`, or `bestmove 0000` if there is no legal move.

## Checking it works

### Perft

```powershell
.\build\perft.exe
```

This counts every move sequence from the starting position for depths 1 to 6 and compares the totals with the known values:

```text
Depth 1: 20
Depth 2: 400
Depth 3: 8902
Depth 4: 197281
Depth 5: 4865609
Depth 6: 119060324
```

If a count is wrong it prints the expected one to stderr and exits with a non-zero code. If they all match, it exits with 0.

### Benchmark

```powershell
.\build\lazy_smp_benchmark.exe
```
