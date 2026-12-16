add_executable(game_tests
    src/test_main.c
    src/test_aiv_vector.c
    src/test_aiv_list.c
    src/test_aiv_dictionary.c
    src/test_pool.c
    src/test_collision.c
    src/test_anim.c
    src/test_rng.c
    src/test_highscore.c
    src/test_level.c
    src/test_player.c
    src/test_world.c
)
target_link_libraries(game_tests PRIVATE game_core aiv_collections clove-unit)

add_test(NAME game_tests COMMAND game_tests)
