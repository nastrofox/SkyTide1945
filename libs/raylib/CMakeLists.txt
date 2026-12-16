# raylib 6.2 precompilata (presa da workbench/02_raylib-intro).
# Non la compiliamo: creiamo un target "IMPORTED" che descrive dove sono
# header, import library (.lib) e DLL. Chi fa target_link_libraries(... raylib)
# riceve automaticamente include path, define e libreria da linkare.
add_library(raylib SHARED IMPORTED GLOBAL)

set_target_properties(raylib PROPERTIES
    IMPORTED_LOCATION             "${CMAKE_CURRENT_SOURCE_DIR}/lib/raylib.dll"
    IMPORTED_IMPLIB               "${CMAKE_CURRENT_SOURCE_DIR}/lib/raylibdll.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include"
    INTERFACE_COMPILE_DEFINITIONS "USE_LIBTYPE_SHARED"
)

# Solo gli header (per la logica di gioco che usa i tipi Vector2/Rectangle
# ma NON chiama funzioni di raylib: cosi' i test non hanno bisogno della DLL)
add_library(raylib_headers INTERFACE)
target_include_directories(raylib_headers SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
