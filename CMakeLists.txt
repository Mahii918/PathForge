cmake_minimum_required(VERSION 3.24)
project(PathForge VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
    UPDATE_DISCONNECTED TRUE
)
FetchContent_MakeAvailable(raylib)

function(pathforge_configure_target target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(pathforge_grid STATIC src/core/Grid.cpp src/core/MapGenerator.cpp)
target_include_directories(pathforge_grid PUBLIC include)
pathforge_configure_target(pathforge_grid)

add_library(pathforge_search STATIC src/algorithms/Pathfinder.cpp src/core/SearchPlayback.cpp)
target_link_libraries(pathforge_search PUBLIC pathforge_grid)
pathforge_configure_target(pathforge_search)

add_executable(PathForge src/main.cpp src/ui/GridEditor.cpp)
target_link_libraries(PathForge PRIVATE pathforge_search raylib)
pathforge_configure_target(PathForge)

include(CTest)
if(BUILD_TESTING)
    add_executable(pathforge_grid_tests tests/GridTests.cpp)
    target_link_libraries(pathforge_grid_tests PRIVATE pathforge_grid)
    pathforge_configure_target(pathforge_grid_tests)
    add_test(NAME GridTests COMMAND pathforge_grid_tests)

    add_executable(pathforge_search_tests tests/PathfinderTests.cpp)
    target_link_libraries(pathforge_search_tests PRIVATE pathforge_search)
    pathforge_configure_target(pathforge_search_tests)
    add_test(NAME PathfinderTests COMMAND pathforge_search_tests)

    add_executable(pathforge_playback_tests tests/SearchPlaybackTests.cpp)
    target_link_libraries(pathforge_playback_tests PRIVATE pathforge_search)
    pathforge_configure_target(pathforge_playback_tests)
    add_test(NAME SearchPlaybackTests COMMAND pathforge_playback_tests)

    add_executable(pathforge_map_tests tests/MapGeneratorTests.cpp)
    target_link_libraries(pathforge_map_tests PRIVATE pathforge_search)
    pathforge_configure_target(pathforge_map_tests)
    add_test(NAME MapGeneratorTests COMMAND pathforge_map_tests)
endif()
