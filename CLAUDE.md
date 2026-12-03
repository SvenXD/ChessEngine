# Project context for Claude

This file describes the repository as it exists now. Read the relevant source
before editing it; some older notes under `test/` describe an earlier project
layout and are not an accurate map of the current code.

## Project at a glance

This is a C++17 chess engine using 64-bit bitboards. The repository currently
contains a Raylib desktop GUI, a separate UCI executable, a perft checker, and
a Lazy SMP timing program. The engine's main flow is:

`Position` -> attack tables and move generation -> make/unmake -> search ->
evaluation

The GUI and UCI executable are separate programs with separate `main`
functions. The GUI has local and Lichess screens. UCI does not use the GUI's
`GameManager` or `Player` classes.

## Current project layout

### Root files

- `CMakeLists.txt`: CMake 3.16+ project using C++17. It creates libraries for
  the engine modules and executable targets described under [Build](#build).
- `README.md`: User-facing feature summary and basic build instructions.
- `CLAUDE.md`: This project guide.
- `main.cpp`: Raylib GUI entry point. Initializes attack tables and Zobrist
  seeds, loads the transposition table, runs the menu/screens, and saves the
  table on normal exit.
- `.gitignore`: Ignores local VS Code settings, build output, executables,
  object files, several local development files, and
  `transposition_table.bin`.

### Engine modules

#### `Utils/`

- `types.h`: Shared bitboard, square, side, piece, and castling-right types,
  plus basic square/rank/file helpers.
- `bit_utils.h`: Set, clear, test, count, and remove-bit helpers for bitboards.
- `fixed_list.h`: `FixedList<T, N>` stores up to `N` values in a fixed-size
  array and tracks how many have been added. `pushBack` appends one value and
  throws `std::length_error` if full. `clear` resets the count; `size`,
  `capacity`, `empty`, indexing, and iteration are available. It does not
  allocate a vector or grow automatically, and its indexing operator does not
  check bounds. Move generation uses `FixedList<Move, 256>` directly.

#### `Exceptions/`

- `exceptions.h`: `ChessException` is the base runtime exception.
  `ChessFileException` reports file persistence problems, and
  `ChessAPIException` reports Lichess/API problems.

#### `Attacks/`

- `precomputed.h/.cpp`: Shared pawn, knight, and king attack tables.
  `init_attack_tables()` fills them during application startup.
- `sliding.h/.cpp`: Rook and bishop ray attacks, stopping at the first blocker
  while including that blocker square; queen attacks combine both.

#### `Board/`

- `move.h/.cpp`: A `Move` is a packed 16-bit value containing source square,
  destination square, and move flag. Helpers create/decode moves, identify
  captures/promotions, and print coordinate notation such as `e2e4` or
  `e7e8q`.
- `position.h/.cpp`: `Position` stores piece bitboards, side occupancies,
  total occupancy, side to move, castling rights, en-passant target, move
  counters, and an undo stack. It also provides square lookup, FEN parsing,
  board printing, and check/attack queries. Equality compares freshly
  calculated Zobrist hashes; it does not compare the move counters.
- `zobrist.h/.cpp`: Generates deterministic Zobrist keys and calculates a
  hash from pieces, side to move, castling rights, and the en-passant file.
  The current search calls `Zobrist::createHash(position)` when needed; do not
  assume the `Position::hash` field is kept up to date.

#### `MoveGen/`

- `movegen.h/.cpp`: Generates candidate moves for the side to move, including
  pawn moves, captures, promotions, en passant, ordinary pieces, and castling.
  The result is generally pseudo-legal: callers still need to make each move
  and reject it if the moving side's king is in check. Castling generation
  checks the path and attacked king squares.

#### `MakeMove/`

- `makemove.h/.cpp`: Applies and reverses moves, including captures,
  en-passant capture, promotion, castling rook movement, castling rights,
  en-passant target, move counters, and undo information.

#### `Eval/`

- `evaluate.h/.cpp`: Scores material and piece-square table values, blends
  middlegame and endgame scores based on remaining material, and returns the
  result from the side-to-move perspective.
- `pst.h`: The middlegame and endgame 64-square tables used by `evaluate`.

#### `Search/`

- `final_rebuilt.h/.cpp`: Public search functions and the search implementation:
  negamax with alpha-beta pruning, a shared transposition table, and parallel
  workers. `parallelSearch(position, depth, threadCount)` returns a move.
  `saveTranspositionTable`, `loadTranspositionTable`, and
  `clearTranspositionTable` expose operations on the search module's single
  16 MB table.
- `transpositiontable.h/.cpp`: Dynamically allocates the table entries,
  packs a move, score, depth, and bound flag into entry data, and supports
  clearing, storing, and probing. Atomic key/data fields are used by parallel
  workers.

Current search notes:

- At depth zero, negamax currently returns `evaluate(position)` directly.
  There is no quiescence search.
- There is no MVV-LVA move ordering. A matching transposition-table move is
  moved to the front, but other moves are not sorted.
- The depth-zero terminal-position behavior is listed for review in the local
  TODO notes; do not silently assume it is already handled.

#### `Serialization/`

- `binary_serializer.h/.cpp`: Reads and writes only the transposition table.
  It writes each table entry as its raw 64-bit key and 64-bit data values.
  There is no header or version marker; the reader expects the same table size
  and compatible program/platform representation. Open, short-read, and
  write failures raise `ChessFileException`.

  This is intentionally not game serialization. Do not add saving/loading of
  the board or move history unless the user asks for that scope.

#### `UCI/`

- `uci.h/.cpp`: Reads UCI-like commands from standard input. It parses
  `position startpos` or FEN plus coordinate moves, parses a requested search
  depth from `go`, calls `parallelSearch`, and prints `bestmove`. Supported
  loop commands include `uci`, `isready`, `ucinewgame`, `position`, `go`, and
  `quit`.
- `Apps/uci_main.cpp`: The UCI executable entry point. Seeds Zobrist keys,
  attempts to load the table, runs `uci_loop()`, then saves the table.

The UCI command responses are basic; do not describe the implementation as a
complete standards-compliant UCI engine without checking the current code.

#### `Players/` and `Game/`

- `Players/player.h`: Abstract move-provider interface:
  `getSelectedMove(Position&, Move&)`.
- `Players/humanplayer.h/.cpp`: Holds a submitted GUI move and returns it once
  when the game manager requests a move.
- `Players/lichessplayer.h/.cpp`: Wraps `LichessCommunicator` for challenge,
  stream, and move operations. Its `getSelectedMove` currently runs a
  depth-6, four-thread engine search.
- `Game/game_manager.h/.cpp`: Owns the current local `Position` and move
  history. It resets from FEN, checks a candidate against generated moves,
  rejects moves that leave the mover in check, applies accepted moves, asks a
  `Player` for a move, and undoes the last move. It is used by local GUI play,
  not by UCI.

The Lichess responsibilities are not fully separated yet: the GUI calls
`LichessPlayer`, but `LichessCommunicator::streamGame` currently parses the
stream, rebuilds positions, runs search, and sends the engine move itself.
Keep the existing call direction in mind: `LichessPlayer` owns and calls its
communicator. Do not redesign this flow unless asked.

#### `LichessCommunicator/`

- `lichesscommunicator.h/.cpp`: Uses the `curl` command-line program to accept
  challenges, stream a game, and submit moves. The stream handling and its
  simple JSON-value extraction are implemented here. The GUI asks for the API
  token at runtime; do not put real tokens in source, documentation, logs, or
  commits.

#### `Gui/`

- `screens.h`: Declares local-game initialization, per-frame drawing, and
  cleanup, plus the Lichess screen frame function.
- `ui.h`: Small Raylib button and text-input helpers. It undefines Raylib's
  `WHITE` and `BLACK` macros because they conflict with the engine's side names.
- `local_screen.cpp`: Draws the board, handles mouse input, passes human
  moves through `HumanPlayer` and `GameManager`, runs the local engine search,
  and displays checkmate/stalemate state.
- `lichess_screen.cpp`: Collects a token and game/challenge ID, then constructs
  a `LichessPlayer` to accept a challenge or stream a game.

#### `benchmarks/`

- `perft.cpp`: Counts legal move-tree nodes from the starting position at
  depths 1 through 6 and checks them against the known expected counts.
- `lazy_smp.cpp`: Searches the same test position at depth 3 with 1, 2, and 4
  threads and prints CSV-like timing output. It clears the transposition table
  before each search. Currently the timer starts before the clear, so the
  clearing time is included in each measurement.

#### `assets/`

- `assets/cburnett/blue.png`: Board background.
- `assets/cburnett/*_png_shadow_128px.png`: The twelve white/black piece
  images loaded by the GUI.

### Local or ignored material

- `.vscode/tasks.json`: Local VS Code g++/Raylib build task. `.vscode/` is
  ignored by Git and its paths are specific to this machine.
- `test/`: Ignored local notes and older experimental source files. It
  currently contains `Anteproyectocontext.txt`, `ProjectStructure.txt`,
  `TODO`, and older standalone sources. `ProjectStructure.txt` describes an
  outdated layout and contains claims that no longer match the source (for
  example, it says UCI is not connected to search). Use the current CMake file
  and source instead. The TODO contains user-requested future work, including
  clearer evaluation/search/position comments, checking depth-zero search
  behavior, and addressing hardcoded paths.
- `build/`, `build-asan/`, `main.exe`, and `transposition_table.bin` are local
  outputs/data, not source modules. `build-asan/` is from a failed sanitizer
  configuration and should not be treated as a valid build.

## CMake module relationships

`addEngineModule` collects the `.cpp` files directly inside each module folder.
Modules with source files become static libraries; header-only modules become
interface libraries. The current module targets and their main dependencies
are:

- `utils`, `exceptions`, `attacks`: shared base modules.
- `board`: `attacks`, `utils`.
- `movegen`: `board`, `attacks`.
- `makemove`: `board`, `utils`.
- `eval`: `board`, `utils`.
- `serialization`: `exceptions`.
- `search`: `eval`, `movegen`, `makemove`, `board`, `attacks`,
  `serialization`, and `Threads::Threads`.
- `uci`: `search`, `movegen`, `makemove`, `board`, `attacks`.
- `lichess`: `uci`, `search`, `exceptions`.
- `players`: `board`, `lichess`.
- `game`: `players`, `board`, `movegen`, `makemove`.

The GUI executable also links Raylib and Windows graphics/system libraries.
Perft links move generation, make/unmake, board, and attacks. The Lazy SMP
benchmark links search, board, and attacks.

## Runtime flows

### GUI

`main.cpp` initializes attack tables and Zobrist keys, attempts to load
`transposition_table.bin`, opens the Raylib window, and switches between the
menu, local-game screen, and Lichess screen. On normal exit it saves the
transposition table. The table path is relative to the process's current
working directory.

Local play uses `GameManager` for board state/history and `HumanPlayer` for
the submitted mouse move. The bot search is called directly from the local
screen and its result is applied through `GameManager`.

The Lichess screen creates a `LichessPlayer`; that player calls its
`LichessCommunicator`. The current stream-and-play loop lives largely in the
communicator rather than in `GameManager`.

### UCI

The operating system starts `Apps/uci_main.cpp`. It loads the transposition
table and enters `uci_loop()`. The UCI module owns a separate `Position`,
parses commands, calls search for `go`, and prints a best move. It saves the
table when the loop exits.

### Persistence

Both apps use the same relative filename, `transposition_table.bin`. A missing
file on startup is reported and the app continues with its initially empty
table. A truncated file raises an exception; entries read before the failure
may already have been copied into memory. Only the search table is persisted;
local game state and move history are not.

## Build

The configured targets are:

- `chess_gui`
- `chess_uci`
- `perft`
- `lazy_smp_benchmark`

From PowerShell at the repository root:

```powershell
cmake -S . -B build
cmake --build build
```

With the current Makefiles-style build, the executables are normally in
`build\`. For example:

```powershell
.\build\chess_gui.exe
.\build\chess_uci.exe
.\build\perft.exe
.\build\lazy_smp_benchmark.exe
```

Run the GUI from the repository root so its relative `assets/` and
`transposition_table.bin` paths resolve there. CMake also copies `assets/`
beside the GUI executable.

Build configuration caveats:

- `CMakeLists.txt` currently hardcodes Raylib under
  `C:/raylib/raylib/src` and uses GNU-style `-I`/`-L` options. This is a
  machine-specific setup, not a portable Raylib configuration.
- There are no GUI/ASan CMake options, no CTest setup, and no
  `foundation_tests` target. Do not add extra build options or test targets
  without being asked.
- The attempted MSYS2 UCRT GCC AddressSanitizer build failed because that
  installation could not find `libasan`. ASan validation is unresolved; do not
  claim it passed or assume that installing Linux is required. Visual Studio's
  compiler is installed, but a working sanitizer configuration with the
  current Windows setup has not been established.

## Project decisions and editing constraints

- Preserve the working engine modules and GUI. The user has described the
  existing core engine and GUI as functional; do not rewrite them as part of
  unrelated integration work.
- Keep changes limited to what was requested. Do not invent extra folders,
  test executables, setup systems, or features because they seem like good
  practice.
- Keep new functions and variables in lowercase camelCase. Existing code has
  older snake_case names; do not mass-rename them.
- Prefer straightforward, beginner-readable C++. Do not add `std::optional`,
  `noexcept`, `static_assert`, or complicated declarations/templates without
  an explicit need and user approval.
- Move generation should continue writing directly into `FixedList<Move, 256>`.
- LichessPlayer is the player-facing layer and should call
  LichessCommunicator; do not bypass that direction in new integration code.
- Persistence currently means the transposition table only, not saved games
  or move history.
- Read the current working tree before editing. Preserve existing user changes
  and do not revert unrelated work.

## Known work not completed

- Address the TODO items only when requested: clarify the evaluation, search,
  and position code; improve en-passant/castling comments; inspect the
  depth-zero search behavior; and remove/fix hardcoded paths.
- Quiescence search and MVV-LVA ordering are not implemented.
- The benchmark clears the table between runs but includes that clear in its
  timed interval.
- ASan has not been successfully run with the currently configured MSYS2 GCC.
- The old proposal in `test/Anteproyectocontext.txt` mentions saving a game
  and move history. The user later explicitly limited the current serializer
  to the transposition table; do not implement game/history persistence unless
  that decision is changed by the user.
- A normal CMake build of the four current targets was previously verified;
  rerun it after source or build-configuration changes.
