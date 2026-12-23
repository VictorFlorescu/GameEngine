#https://github.com/meemknight/raylibCmakeSetup
#Version 1.0.0

cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)

#! ! ! ! ! ! !
#set this to true to ship the game!
#basically this will change the RESOURCES_PATH to be the local path
#! ! ! ! ! ! !
#DELETE THE OUT FOLDER AFTER CHANGING THIS BECAUSE VISUAL STUDIO DOESN'T SEEM TO RECOGNIZE THIS CHANGE AND REBUILD!
option(PRODUCTION_BUILD "Make this a production build" OFF)
#DELETE THE OUT FOLDER AFTER CHANGING THIS BECAUSE VISUAL STUDIO DOESN'T SEEM TO RECOGNIZE THIS CHANGE AND REBUILD!

if(MSVC) 
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Release>:Release>")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options(/arch:AVX2) #make sure SIMD optimizations take place
endif()

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE) #link time optimization

# Ensure SFML is built as static libraries
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build Raylib as static libraries" FORCE)




project(mygame)




#Add raylib, and here you would add other libraries if needed! 
add_subdirectory(thirdparty/raylib-5.0)
add_subdirectory(thirdparty/imgui-docking)
add_subdirectory(thirdparty/rlImGui)


# Phase 0: Engine.dll + GameHost.exe + EditorHost.exe live in cmake/EngineTargets.cmake
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/EngineTargets.cmake")

if(PRODUCTION_BUILD)
	set_target_properties(Engine PROPERTIES
		COMPILE_DEFINITIONS "RESOURCES_PATH=\"./resources/\";PRODUCTION_BUILD=1"
	)
else()
	target_compile_definitions(Engine PUBLIC
		RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/resources/"
		PRODUCTION_BUILD=0
	)
endif()

# Phase 0: embed .NET 8 runtime (nethost + hostfxr) into Engine.dll
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DotNetEmbedding.cmake")
engine_enable_dotnet(Engine)

# test_dnethost compiles DotNetHost directly (no window / Engine.dll needed)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/DotNetHost.cpp")
  add_executable(test_dnethost
    tests/scripting/test_dnethost.cpp
    src/scripting/DotNetHost.cpp
  )
  target_include_directories(test_dnethost PRIVATE src include)
  set_target_properties(test_dnethost PROPERTIES
    CXX_STANDARD 20
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  )
  file(GLOB _dotnet_test_dirs
    "$ENV{ProgramFiles}/dotnet/packs/Microsoft.NETCore.App.Host.win-x64/8.0.*/runtimes/win-x64/native")
  list(SORT _dotnet_test_dirs)
  list(GET _dotnet_test_dirs -1 _dotnet_test_native)
  target_include_directories(test_dnethost PRIVATE "${_dotnet_test_native}")
  target_link_libraries(test_dnethost PRIVATE "${_dotnet_test_native}/nethost.lib")
  add_custom_command(TARGET test_dnethost POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${_dotnet_test_native}/nethost.dll" "$<TARGET_FILE_DIR:test_dnethost>/nethost.dll")
endif()

# test_gamehost: GameHost -> DotNetHost -> Game.dll integration test
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_gamehost.cpp")
  add_executable(test_gamehost tests/integration/test_gamehost.cpp)
  target_link_libraries(test_gamehost PRIVATE Engine)
  set_target_properties(test_gamehost PROPERTIES
    CXX_STANDARD 20
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  )
endif()

# test_layout_cpp: C++ half of blittable struct layout verification
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/marshaling/test_layout.cpp")
  add_executable(test_layout_cpp tests/marshaling/test_layout.cpp)
  target_include_directories(test_layout_cpp PRIVATE include)
  set_target_properties(test_layout_cpp PROPERTIES
    CXX_STANDARD 20
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  )
endif()

# test_editorhost: EditorHost flow without Editor.dll
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_editorhost.cpp")
  add_executable(test_editorhost tests/integration/test_editorhost.cpp)
  target_link_libraries(test_editorhost PRIVATE Engine)
  set_target_properties(test_editorhost PROPERTIES
    CXX_STANDARD 20
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  )
endif()

# test_phase0_full: Phase 0 full stack smoke test
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_phase0_full.cpp")
  add_executable(test_phase0_full tests/integration/test_phase0_full.cpp)
  target_link_libraries(test_phase0_full PRIVATE Engine)
  set_target_properties(test_phase0_full PROPERTIES
    CXX_STANDARD 20
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  )
endif()

if(MSVC) # If using the VS compiler...
	target_compile_definitions(Engine PUBLIC _CRT_SECURE_NO_WARNINGS)
	#YOU CAN REMOVE THE CONSOLE WITH THIS LINE! YOU CAN EVEN DO AN IF PRODUCTION_BUILD TO REMOVE IT ONLY IN PRODUCTION BUILDS
	#set_target_properties(GameHost PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup") #no console
endif()
