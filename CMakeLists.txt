cmake_minimum_required(VERSION 3.20)
project(Game1945 VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
    add_compile_options(/W3 /utf-8)
    # fopen, sprintf, ... sono "deprecate" solo per MSVC: usiamo il C standard
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(libs/raylib)            # target importato "raylib" (DLL gia' compilata)
add_subdirectory(libs/clove-unit)        # target "clove-unit" (header only)
add_subdirectory(libs/aiv-collections)   # libreria statica: vector, list, dictionary
add_subdirectory(game)                   # game_core (logica) + 1945.exe (grafica/audio)

enable_testing()
add_subdirectory(tests)                  # game_tests.exe (clove-unit)
