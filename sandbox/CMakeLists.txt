file(GLOB_RECURSE SANDBOX_SOURCES CONFIGURE_DEPENDS source/*.cpp)

add_executable(sandbox ${SANDBOX_SOURCES})

target_link_libraries(sandbox PRIVATE engine)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SANDBOX_SOURCES})