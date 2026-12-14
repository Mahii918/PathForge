# PathForge architecture

Phase 2 implements `Grid`, `Cell`, and the Raylib grid editor. `Grid` stores cells in a flat, row-major vector and keeps the endpoint positions separately. It validates edits so callers share the same rules for bounds, walls, and endpoints. `GridEditor` translates pointer coordinates into row and column indices and uses those same cell bounds when drawing. The diagram below describes the planned application.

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

The grid uses four-way movement and charges the cost of entering a cell. Terrain stays separate from playback state so the same grid can drive either algorithm or both comparison panes. Dijkstra prioritizes distance from the start. A* adds Manhattan distance scaled by the minimum entering cost. Both implementations will discard stale heap entries and reconstruct routes using parent cells.

The main thread will own Raylib, grid edits, animation, and movement. The worker will take a snapshot by value, compute independently, and publish results through a mutex-protected handoff. Each request will carry an ID so edits can invalidate old results. Atomic cancellation will let the worker stop early, and the controller will join it before shutdown. The worker keeps the render loop responsive while the search does its work on the snapshot.

## Phase roadmap

| Phase | Deliverable | Status |
| --- | --- | --- |
| 1 | CMake, Raylib, and native window | Complete. Manually verified launch, centered layout during resizing, and Esc to close. |
| 2 | Interactive grid and endpoint editing | Complete. Debug build and CTest passed. Wall painting, erasing, and destination placement verified manually. |
| 3 | Dijkstra, A*, and algorithm tests | Pending |
| 4 | Search event playback and controls | Pending |
| 5 | Weighted terrain, maze generation, and configurable dimensions | Pending |
| 6 | Side-by-side comparison and repeated benchmarking | Pending |
| 7 | Worker thread, cancellation, and result handoff | Pending |
| 8 | Player movement, route following, and replanning | Pending |
| 9 | Interface polish, shortcuts, and help | Pending |
| 10 | Full test pass, measured benchmarks, screenshots, and publication preparation | Pending |
