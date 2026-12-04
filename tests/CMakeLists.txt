file(GLOB_RECURSE TESTS_SOURCES CONFIGURE_DEPENDS source/*.h source/*.cpp)

add_executable(tests ${TESTS_SOURCES})
target_link_libraries(tests PRIVATE math)
target_compile_options(tests PRIVATE /W4 /permissive-)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${TESTS_SOURCES})

# tests run after every build => failure stops the build
add_custom_command(TARGET tests POST_BUILD COMMAND $<TARGET_FILE:tests>)
