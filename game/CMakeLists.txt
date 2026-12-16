add_library(game_core STATIC
    src/anim.c
    src/boss.c
    src/collision.c
    src/enemy.c
    src/highscore.c
    src/level.c
    src/player.c
    src/pool.c
    src/rng.c
    src/world.c
)
target_include_directories(game_core PUBLIC include)
target_link_libraries(game_core PUBLIC aiv_collections raylib_headers)
if(NOT MSVC)
    target_link_libraries(game_core PUBLIC m)   # sinf/cosf/sqrtf su Linux/macOS
endif()

add_executable(game1945
    src/main.c
    src/assets.c
    src/audio.c
    src/input.c
    src/render.c
    src/screens.c
)
set_target_properties(game1945 PROPERTIES OUTPUT_NAME "1945")
target_link_libraries(game1945 PRIVATE game_core raylib)

# In Release il gioco parte senza la finestra nera della console.
# WIN32_EXECUTABLE vorrebbe WinMain(): con /ENTRY:mainCRTStartup teniamo il nostro main().
if(MSVC)
    set_target_properties(game1945 PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    target_link_options(game1945 PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
endif()

# Dopo ogni compilazione copiamo accanto all'eseguibile la DLL di raylib e gli
# asset: cosi' 1945.exe si avvia subito, anche con doppio click.
add_custom_command(TARGET game1945 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:raylib> $<TARGET_FILE_DIR:game1945>
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:game1945>/assets
    COMMENT "Copio raylib.dll e la cartella assets accanto a 1945.exe"
)

set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT game1945)

install(TARGETS game1945 RUNTIME DESTINATION .)
install(FILES $<TARGET_FILE:raylib> DESTINATION .)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/assets DESTINATION .)
install(FILES ${PROJECT_SOURCE_DIR}/README.md DESTINATION .)
