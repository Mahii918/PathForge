# PathForge

PathForge is a native C++17 desktop project for exploring shortest paths through a grid with obstacles and weighted terrain. The project will show how Dijkstra and A* solve the same map and let players navigate while the map changes.

Phase 1 contains the resizable Raylib window and CMake build. See the [architecture and phase roadmap](docs/architecture.md) for the remaining work.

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
New-Item -ItemType File -Path 'CMakeLists.txt', '.gitignore', 'src/main.cpp', 'README.md', 'docs/architecture.md' | Out-Null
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

## Verify Phase 1

1. Launch `PathForge.exe` and check for a navy window titled **PathForge**.
2. Drag an edge to resize it and check that the title and close hint stay centered. The application requests a minimum size of 400 × 280 pixels.
3. Press **Esc**, then launch the program again and close it using the window's **X**. Both actions should return to PowerShell with exit code `0`, which you can inspect with `$LASTEXITCODE`.

The algorithm and controller tests will use CTest as those components are added. Benchmarks and screenshots will be recorded after the corresponding modes can be run.
