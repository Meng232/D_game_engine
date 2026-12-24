cmake_minimum_required(VERSION 3.12)
project(Engine)

set(CMAKE_CXX_STANDARD 17)

# Fix "code page 936" encoding warning - use UTF-8 for source files
if(MSVC)
  add_compile_options(/utf-8)
  # Fix C1041/PDB contention under parallel builds on Windows
  add_compile_options(/FS)
endif()

file(GLOB copyResources "./assets" "./thirdParty/libs/assimp/assimp-vc143-mtd.dll")
file(COPY ${copyResources} DESTINATION ${CMAKE_BINARY_DIR})
file(COPY "./script/levels" DESTINATION ${CMAKE_BINARY_DIR}/levels)

include_directories(
SYSTEM ${CMAKE_CURRENT_SOURCE_DIR}/thirdParty/include
${CMAKE_CURRENT_SOURCE_DIR}/ff
${CMAKE_CURRENT_SOURCE_DIR}/gg)

link_directories(
	SYSTEM ${CMAKE_CURRENT_SOURCE_DIR}/thirdParty/libs/glfw
	SYSTEM ${CMAKE_CURRENT_SOURCE_DIR}/thirdParty/libs/assimp
)

add_subdirectory(ff)
add_subdirectory(gg)
add_subdirectory(thirdParty/duktape)
add_subdirectory(startup)


add_executable(animation "examples/animation.cpp")
add_executable(gameTest "startup/gameTest.cpp")


target_compile_definitions(gameTest PRIVATE SCRIPT_LEVELS_DIR="${CMAKE_SOURCE_DIR}/script/levels")

target_link_libraries(animation ff_lib glfw3.lib assimp-vc143-mtd.lib zlibstaticd.lib)
target_link_libraries(gameTest ff_lib gg_lib gs_lib glfw3.lib assimp-vc143-mtd.lib zlibstaticd.lib)