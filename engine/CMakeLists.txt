file(GLOB_RECURSE ENGINE_HEADERS CONFIGURE_DEPENDS include/*.h)
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS source/*.cpp)

set(VULKAN_MINIMUM_VERSION 1.3)

find_package(Vulkan ${VULKAN_MINIMUM_VERSION})

# missing or outdated sdk => explicit message instead of the generic cmake error
if (NOT Vulkan_FOUND)
	if (Vulkan_VERSION)
		set(VULKAN_SDK_STATUS "found version ${Vulkan_VERSION} is too old")
	else()
		set(VULKAN_SDK_STATUS "not found")
	endif()

	message(FATAL_ERROR "vulkan sdk ${VULKAN_MINIMUM_VERSION} or newer required (${VULKAN_SDK_STATUS}): install it from https://vulkan.lunarg.com/sdk/home, reopen the terminal, then run generate.bat again")
endif()

add_library(engine STATIC ${ENGINE_HEADERS} ${ENGINE_SOURCES})

target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC math Vulkan::Vulkan PRIVATE glfw)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${ENGINE_HEADERS} ${ENGINE_SOURCES})