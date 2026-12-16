add_library(aiv_collections STATIC
    src/aiv_vector.c
    src/aiv_list.c
    src/aiv_dictionary.c
)

target_include_directories(aiv_collections PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
