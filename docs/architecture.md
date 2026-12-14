# PathForge architecture

Phase 4 includes the grid editor, search engine, and a separate search playback layer. `Grid` stores cells in a flat, row-major vector and keeps the endpoint positions separately. It validates edits so callers share the same rules for bounds, walls, and endpoints. `GridEditor` translates pointer coordinates into row and column indices and uses those same cell bounds when drawing. The diagram below describes the planned application.

```mermaid
flowchart LR
    Input[Raylib input] --> App[Application]
    App --> Grid[Grid and terrain]
    App --> Game[GameController]
    App --> Search[SearchController]
    Grid --> Snapshot[Immutable grid snapshot]
    Snapshot --> Worker[Worker thread]
    Search --> Worker
    Worker --> Algorithms[Dijkstra / A* / Benchmark]
    Algorithms --> Results[SearchResult and event history]
    Results --> Search
    Search --> Playback[Main-thread playback]
    Search --> Game
    Grid --> Renderer[Raylib renderer]
    Game --> Renderer
    Playback --> Renderer
```

| Location | Responsibility |
| --- | --- |
| `src/main.cpp`, `include/ui/`, `src/ui/` | `Application` owns the event loop and mode switching. `InputManager` translates input into editing and execution commands. `Renderer` draws terrain, playback, comparison metrics, and player movement. |
| `include/core/`, `src/core/` | `Grid` owns dimensions, endpoints, terrain, and neighbor queries. `Cell` represents terrain and movement cost. `MazeGenerator` produces seeded environments. `SearchController` owns search jobs, cancellation, result synchronization, and playback. |
| `include/algorithms/`, `src/algorithms/` | `Pathfinder` defines the search interface. `Dijkstra` and `AStar` return a `SearchResult` with the route, metrics, and ordered events. The algorithms have no Raylib dependency. |
| `include/game/`, `src/game/` | `GameController` owns movement, collision checks, route following, replanning, and player statistics. |
| `include/utils/`, `src/utils/` | `Benchmark` runs repeated searches and reports median computation time. |
| `tests/` | CTest executables exercise algorithms, grid invariants, and controller behavior without opening a window. |
| `assets/fonts/`, `assets/icons/`, `docs/` | Optional local interface resources and project documentation. The first window uses Raylib's built-in font. |

## Search engine

`Pathfinder` is the common interface for Dijkstra and A*. Both use the same search loop with a minimum heap, a best-known cost per cell, a parent per cell, and a finalized flag. Dijkstra orders the heap by cost from the start. A* adds an estimate computed from Manhattan distance multiplied by the cheapest passable cell's entering cost. Each four-directional move changes Manhattan distance by one, and each move costs at least that minimum. The heuristic is therefore consistent and admissible. If any passable cell costs zero, the heuristic becomes zero.

When a cheaper route reaches a cell, the loop records its new cost and parent and pushes another heap entry. On extraction it checks the entry against the current best cost and the finalized flag. Once the destination is finalized, the algorithm follows its parent chain to the start and reverses it. `SearchResult` carries the resulting sequence, its move count, and the total entering cost. The starting cell costs zero at the beginning of a route. Different optimal routes can have the same cost.

With \(V = R × C\) cells and \(E = O(V)\) traversable edges, both algorithms have worst-case time \(O((V + E) \log V)\) and space \(O(V + E)\). The per-cell arrays and reconstructed route are linear in \(V\). The heap can contain up to \(O(E)\) entries because a successful relaxation can push a new entry. A* scans the grid once to find the minimum entering cost. The heuristic can reduce the number of explored cells while keeping the same worst-case bound. Breadth-first search minimizes move count, so it can choose an expensive route when costs vary.

Entering costs are available in the grid model and search tests. The editor gains weighted-terrain controls in Phase 5.

## Search playback

When requested, the search records frontier insertions, heap extractions, finalizations, and the ordered final path. It returns the entire event history before animation begins. `SearchPlayback` owns the history, cursor, and overlay. It advances according to elapsed frame time, consumes exactly one event when stepping, or applies all pending events in instant mode. Recording is optional so callers can run searches without storing animation events.

The grid editor draws terrain and endpoints from `Grid` and search colors from the overlay. Clearing playback discards the trace. Changing terrain or moving an endpoint invalidates the old trace. Event history takes \(O(E + V)\) space, and the overlay takes \(O(V)\) space.

The comparison preview runs both algorithms against the shared grid, then gives each result its own `SearchPlayback` instance. A shared frame interval and event rate advance the traces independently so each can finish at its own time. The visited count increments as the replay finalizes each cell. Editing either comparison grid changes the same terrain and clears both overlays.

## Planned threading

The main thread will own Raylib, grid edits, animation, and movement. The worker will take a snapshot by value, compute independently, and publish results through a mutex-protected handoff. Each request will carry an ID so edits can invalidate old results. Atomic cancellation will let the worker stop early, and the controller will join it before shutdown. The worker keeps the render loop responsive while the search does its work on the snapshot.

## Phase roadmap

| Phase | Deliverable | Status |
| --- | --- | --- |
| 1 | CMake, Raylib, and native window | Complete. Manually verified launch, centered layout during resizing, and Esc to close. |
| 2 | Interactive grid and endpoint editing | Complete. Debug build and CTest passed. Wall painting, erasing, and destination placement verified manually. |
| 3 | Dijkstra, A*, and algorithm tests | Complete. Debug build and both CTest suites passed. The search suite also passed in the user's local PowerShell session. |
| 4 | Search event playback and controls | Complete. Debug build and all three CTest suites passed. The user verified playback in the desktop editor. |
| 5 | Weighted terrain, maze generation, and configurable dimensions | Pending |
| 6 | Side-by-side comparison and repeated benchmarking | Comparison preview implemented. Timing metrics and repeated benchmarking pending. |
| 7 | Worker thread, cancellation, and result handoff | Pending |
| 8 | Player movement, route following, and replanning | Pending |
| 9 | Interface polish, shortcuts, and help | Pending |
| 10 | Full test pass, measured benchmarks, screenshots, and publication preparation | Pending |
