file(GLOB_RECURSE ENGINE_HEADERS CONFIGURE_DEPENDS include/*.h)
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS source/*.cpp)

find_package(Vulkan REQUIRED)

add_library(engine STATIC ${ENGINE_HEADERS} ${ENGINE_SOURCES})

target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC math Vulkan::Vulkan PRIVATE glfw)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${ENGINE_HEADERS} ${ENGINE_SOURCES})