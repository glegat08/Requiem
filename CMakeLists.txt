cmake_minimum_required(VERSION 3.20)
project(Requiem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external)
add_subdirectory(math)
add_subdirectory(engine)
add_subdirectory(sandbox)
add_subdirectory(tests)

# f5 launches sandbox
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT sandbox)