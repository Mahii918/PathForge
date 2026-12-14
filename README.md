# PathForge

PathForge is a native C++17 desktop project for exploring shortest paths through a grid with obstacles and weighted terrain. The project will show how Dijkstra and A* solve the same map and let players navigate while the map changes.

The resizable Raylib window has an interactive 30 × 40 grid for painting walls, erasing them, and moving the endpoints. Run Dijkstra or A* to see its frontier, explored cells, and final route. Play the search at your chosen speed, step through it one event at a time, or show the result instantly. See the [architecture and phase roadmap](docs/architecture.md).

**Map tools** are on the left. The grid and its color legend are in the middle. **Algorithm** and **Playback** are on the right. The strip along the bottom shows editing hints and search results.

## Terrain and map setup

- Select **Terrain** or press **5**, choose **3**, **5**, or **10**, and paint open squares. That number is the cost of entering the square. Unpainted squares cost 1. **Erase** or right-drag restores the normal cost.
- Open **Map setup** to replace the grid. Choose **Empty** for a clean map, **Random walls** to set a wall density, or **Maze** for a maze with a route from start to goal. Rows can range from 8 to 60 and columns from 8 to 80.
- For random walls and mazes, enter a seed to replay the same setup later. Use the same map type, dimensions, seed, and density setting. Random walls can block all routes, and the status strip tells you when that happens.

## Compare Dijkstra and A*

Select **Compare** at the top, then choose **Run both**. Dijkstra appears on the left and A* on the right. At narrow window sizes, Dijkstra appears above A*. Either grid can edit the shared map. Both traces use the same playback controls and speed. **Step** advances each unfinished trace by one event.

Each grid shows how many cells its algorithm has visited so far. When its trace finishes, it shows the final path, move count, and total cost. Both algorithms should agree on the optimal cost, even if they choose different paths. Choose **Single view** to return to one grid with your map edits intact.

## Windows 10/11 setup

1. Open Visual Studio Installer and install or complete **Visual Studio 2022 Community** or **Build Tools 2022**. Select **Desktop development with C++**, the **MSVC v143 x64/x86 build tools**, and a **Windows 10 or 11 SDK**. [Microsoft C++ setup for VS Code](https://code.visualstudio.com/docs/cpp/config-msvc/)
2. Install **CMake 3.24 or newer**, **Git for Windows**, and **VS Code**. Add CMake and Git to `PATH` during installation. [CMake](https://cmake.org/download/) · [Git](https://git-scm.com/download/win) · [VS Code](https://code.visualstudio.com/download)
3. Open a fresh PowerShell session. Install the VS Code extensions and open the project folder.

```powershell
cmake --version
git --version
code --install-extension ms-vscode.cpptools
code --install-extension ms-vscode.cmake-tools
code .
```

The Visual Studio CMake generator locates the installed toolchain from ordinary PowerShell. CMake builds the pinned [Raylib 5.5 release](https://github.com/raysan5/raylib/releases/tag/5.5) from source. The first configure downloads Raylib with Git. The application runs offline, and the configured build can reuse its local dependency sources.

## Initialize a fresh workspace

The following commands reproduce the directory and file layout from an empty project folder. Run them only in a fresh folder. The workspace supplied for this project already contains the completed files.

```powershell
git init -b main
$directories = @(
    'assets/fonts', 'assets/icons',
    'include/core', 'include/algorithms', 'include/ui', 'include/game', 'include/utils',
    'src/core', 'src/algorithms', 'src/ui', 'src/game', 'src/utils',
    'tests', 'docs'
)
New-Item -ItemType Directory -Force -Path $directories | Out-Null
$files = @(
    'CMakeLists.txt', '.gitignore', 'src/main.cpp', 'README.md', 'docs/architecture.md',
    'include/core/Grid.hpp', 'src/core/Grid.cpp',
    'include/ui/GridEditor.hpp', 'src/ui/GridEditor.cpp', 'tests/GridTests.cpp',
    'include/algorithms/Pathfinder.hpp', 'src/algorithms/Pathfinder.cpp',
    'tests/PathfinderTests.cpp', 'include/core/SearchPlayback.hpp',
    'src/core/SearchPlayback.cpp', 'tests/SearchPlaybackTests.cpp',
    'include/core/MapGenerator.hpp', 'src/core/MapGenerator.cpp', 'tests/MapGeneratorTests.cpp'
)
New-Item -ItemType File -Path $files | Out-Null
```

Copy the complete file contents into those paths before configuring. Git tracks files, so directories reserved for later phases may be absent in a checkout.

## Build and run

From the project root in PowerShell, run these commands in order.

```powershell
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
cmake --build build --config Debug
.\build\Debug\PathForge.exe
```

If GitHub is inaccessible from the build machine, extract a Raylib 5.5 source archive obtained on a connected machine. Pass the absolute path to the extracted directory that contains Raylib's top-level `CMakeLists.txt`.

```powershell
$raylibSource = 'C:/deps/raylib-5.5'
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64 "-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$raylibSource"
cmake --build build --config Debug
.\build\Debug\PathForge.exe
```

The source override bypasses the dependency download. [CMake FetchContent documentation](https://cmake.org/cmake/help/latest/module/FetchContent.html)

## Verify Phase 2

1. Launch `PathForge.exe`. Look for the green **S** and red **D** on the grid.
2. Select **Wall** or press **1**, then left-click or drag over empty cells. Try dragging across either endpoint. The endpoints should stay in place.
3. Select **Erase** or press **2**, then left-click or drag to erase walls. Right-click or right-drag also erases walls with any selected tool.
4. Select **Start** with **3** or **Goal** with **4** and click an empty cell. Check that the marker moves. Try clicking a wall or the other endpoint. The marker should stay put.
5. Resize the window and confirm the grid stays centered and mouse edits still land on the cell under the pointer. Press **Esc** to close.

## Verify Phase 3

Build the Debug configuration, then run both CTest suites. The second command shows the search suite's output and exercises both algorithms without opening a window.

```powershell
& 'C:/Program Files/CMake/bin/ctest.exe' --test-dir build -C Debug --output-on-failure
& 'C:/Program Files/CMake/bin/ctest.exe' --test-dir build -C Debug -R PathfinderTests -V
```

Expect the suites to pass. The route suite checks that each path starts and ends at the correct cells, moves one cell at a time, avoids walls, and reports the cost of entering each visited cell. It checks a known weighted case where a four-move detour costs 6 and the two-move direct route costs 13. It also covers disconnected grids, zero-cost cells, repeated searches after edits, and 100 seeded random maps.

## Verify Phase 4

1. Launch `PathForge.exe`, drag the speed slider to the left, and press **Start search** in the right panel. Blue **Queued** cells are waiting to be explored. An outline marks the **Current** cell as it is extracted. Teal **Visited** cells have been explored, and the final **Path** is gold.
2. Press **Pause**, then **Step** several times. Each click applies one event. Press **Resume** and check that the status reports **Path found** with a move count and cost.
3. Paint a wall between the endpoints and press **Restart**. Check that the new route goes around the wall. Press **Stop** during playback or **Clear** after it finishes. The wall should stay in place.
4. Select either option under **Algorithm**. To check a failed search, paint walls on the four cells next to the destination and rerun. Wait for the trace to finish. **No path found** should appear in the center of the grid. With **Instant result** on, the finished result appears immediately. Erase a wall to dismiss the notice, then restart.

**Space** starts, pauses, or resumes. **N** steps through an active trace, **R** restarts, and **C** clears the trace. The playback test suite can run without opening the window.

```powershell
& 'C:/Program Files/CMake/bin/ctest.exe' --test-dir build -C Debug -R SearchPlaybackTests --output-on-failure
```

## Verify Phase 5

1. On a fresh map, choose **Terrain**, select **10**, and paint one square directly between the start and goal. Run a search. The gold route should take a short detour to avoid the expensive square. Erase that square and rerun to restore the direct route.
2. Open **Map setup**, select **Maze**, enter **12** rows and **16** columns, and use seed **42**. Click **Replace map** and run a search. Recreate the maze with the same settings to check repeatability.
3. Generate **Random walls** at 100% density. Check that both endpoints remain visible and the status says there is no route. Generate **Empty** to clear the terrain and return to a map you can edit.

```powershell
& 'C:/Program Files/CMake/bin/ctest.exe' --test-dir build -C Debug -R MapGeneratorTests --output-on-failure
```
