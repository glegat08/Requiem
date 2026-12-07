file(GLOB_RECURSE ENGINE_HEADERS CONFIGURE_DEPENDS include/*.h)
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS source/*.cpp)

set(VULKAN_MINIMUM_VERSION 1.3)

# optional => a missing dxc never reported as a missing sdk, checked separately below
find_package(Vulkan ${VULKAN_MINIMUM_VERSION} OPTIONAL_COMPONENTS dxc)

# missing or outdated sdk => explicit message instead of the generic cmake error
if (NOT Vulkan_FOUND)
	if (Vulkan_VERSION)
		set(VULKAN_SDK_STATUS "found version ${Vulkan_VERSION} is too old")
	else()
		set(VULKAN_SDK_STATUS "not found")
	endif()

	message(FATAL_ERROR "vulkan sdk ${VULKAN_MINIMUM_VERSION} or newer required (${VULKAN_SDK_STATUS}): install it from https://vulkan.lunarg.com/sdk/home, reopen the terminal, then run generate.bat again")
endif()

# sdk without its shader compiler, or path cached from an uninstalled sdk => explicit message too
if (NOT Vulkan_dxc_exe_FOUND OR NOT EXISTS "${Vulkan_dxc_EXECUTABLE}")
	message(FATAL_ERROR "dxc shader compiler not found (${Vulkan_dxc_EXECUTABLE}): reinstall the vulkan sdk with its default components, delete the build folder, then run generate.bat again")
endif()

add_library(engine STATIC ${ENGINE_HEADERS} ${ENGINE_SOURCES})

target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC math Vulkan::Vulkan PRIVATE glfw)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${ENGINE_HEADERS} ${ENGINE_SOURCES})

# shaders: hlsl compiled to spir-v by dxc, one output folder per configuration
file(GLOB_RECURSE SHADER_SOURCES CONFIGURE_DEPENDS shaders/*.hlsl)
file(GLOB_RECURSE SHADER_INCLUDES CONFIGURE_DEPENDS shaders/*.hlsli)

set(SHADER_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/shaders/$<CONFIG>)
set(SHADER_MODEL 6_6)
set(SHADER_OUTPUTS)

foreach (SHADER_SOURCE ${SHADER_SOURCES})
	# name.stage.hlsl => stage gives the dxc profile
	get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME_WLE)
	get_filename_component(SHADER_STAGE ${SHADER_NAME} LAST_EXT)

	if (SHADER_STAGE STREQUAL ".vertex")
		set(SHADER_PROFILE vs_${SHADER_MODEL})
	elseif (SHADER_STAGE STREQUAL ".pixel")
		set(SHADER_PROFILE ps_${SHADER_MODEL})
	elseif (SHADER_STAGE STREQUAL ".compute")
		set(SHADER_PROFILE cs_${SHADER_MODEL})
	else()
		message(FATAL_ERROR "unknown shader stage for ${SHADER_SOURCE}: name it name.vertex.hlsl, name.pixel.hlsl or name.compute.hlsl")
	endif()

	set(SHADER_OUTPUT ${SHADER_OUTPUT_DIRECTORY}/${SHADER_NAME}.spv)

	# debug => symbols for renderdoc, no optimization; release => fully optimized
	add_custom_command(
		OUTPUT ${SHADER_OUTPUT}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIRECTORY}
		COMMAND Vulkan::dxc_exe -spirv -fspv-target-env=vulkan1.3 -HV 2021 -WX -T ${SHADER_PROFILE} -E main -I ${CMAKE_CURRENT_SOURCE_DIR}/shaders "$<IF:$<CONFIG:Debug>,-Zi;-Od,-O3>" -Fo ${SHADER_OUTPUT} ${SHADER_SOURCE}
		DEPENDS ${SHADER_SOURCE} ${SHADER_INCLUDES}
		COMMAND_EXPAND_LISTS
		COMMENT "compiling shader ${SHADER_NAME}"
		VERBATIM
	)

	list(APPEND SHADER_OUTPUTS ${SHADER_OUTPUT})
endforeach()

# listed in the ide only => visual studio must not compile them with its own fxc compiler
set_source_files_properties(${SHADER_SOURCES} ${SHADER_INCLUDES} PROPERTIES VS_TOOL_OVERRIDE None)

# outputs as engine sources => compiled with the engine, only when a shader changed
# (a separate custom target is always out of date in visual studio => every shader recompiled each build)
target_sources(engine PRIVATE ${SHADER_SOURCES} ${SHADER_INCLUDES} ${SHADER_OUTPUTS})

target_compile_definitions(engine PRIVATE REQUIEM_SHADER_DIRECTORY="${SHADER_OUTPUT_DIRECTORY}/")

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SHADER_SOURCES} ${SHADER_INCLUDES})