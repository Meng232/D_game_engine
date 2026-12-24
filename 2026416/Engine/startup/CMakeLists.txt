file(GLOB_RECURSE GS *.cpp *.c)
list(FILTER GS EXCLUDE REGEX ".*gameTest\\.cpp$")
list(APPEND GS
	${CMAKE_SOURCE_DIR}/script/src/scriptEngine.cpp
	${CMAKE_SOURCE_DIR}/script/src/bindings.cpp
	${CMAKE_SOURCE_DIR}/script/src/scriptRunner.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/TestMapLoadLevel/TestMapLoadLevel.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/TestMapLoadLevel/chainDropReactiveSystem.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/MapLevel/mapLevelScene.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/MapLevel/mapdata/mapData.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/TwoLevel/mainViewportCamera.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/AnimationLevel/AnimationLevel.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/EntityControlLevel/EntityControlLevel.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/TwoLevel/TwoLevel.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/PhysicsLevel/PhysicsLevel.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/level/PhysicsLevel/physicsDebugBoxes.cpp
)
list(REMOVE_DUPLICATES GS)
add_library(gs_lib ${GS})
if(MSVC)
	target_compile_options(gs_lib PRIVATE /FS)
endif()
target_link_libraries(gs_lib PUBLIC duktape)
target_include_directories(gs_lib PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${CMAKE_SOURCE_DIR}/script/src)
