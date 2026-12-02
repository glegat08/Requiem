file(GLOB_RECURSE MATH_HEADERS CONFIGURE_DEPENDS include/*.h)

add_library(math INTERFACE ${MATH_HEADERS})

target_include_directories(math INTERFACE include)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${MATH_HEADERS})