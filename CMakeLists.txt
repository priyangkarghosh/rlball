cmake_minimum_required(VERSION 3.15)
project(RocketLeagueRL)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Python and pybind11
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)
find_package(pybind11 CONFIG REQUIRED)

# Your existing game library (adjust paths as needed)
add_library(game_core STATIC
    # Add your existing source files here
    core/agent/agent.cpp
    core/scene/game_scene.cpp
    core/physics/world.cpp
    core/physics/arena.cpp
    core/entity/car.cpp
    core/entity/ball.cpp
    # ... other source files
)

target_include_directories(game_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    # Add other include directories
)

target_link_libraries(game_core PUBLIC
    # box2d
    # raylib
    # other dependencies
)

# Python bindings module
pybind11_add_module(rocket_league_env 
    python_bindings.cpp
)

target_link_libraries(rocket_league_env PRIVATE 
    game_core
    pybind11::module
)

# Set output directory for the Python module
set_target_properties(rocket_league_env PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/python
)