# Defines the Phase 0 targets: Engine (SHARED), GameHost, EditorHost.
# Included from the root CMakeLists.txt after raylib/imgui/rlImGui are added.

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/ecs/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/scene/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/systems/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/assets/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/capi/*.cpp"
)

if(ENGINE_SCRIPTING_ENABLED)
  list(APPEND ENGINE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/DotNetHost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/Scripting.cpp"
  )
endif()

# Engine.dll (shared library)
add_library(Engine SHARED ${ENGINE_SOURCES})
target_include_directories(Engine PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/nlohmann"
)
target_link_libraries(Engine PRIVATE raylib_static imgui rlimgui)
target_compile_definitions(Engine PRIVATE ENGINE_EXPORTS)
set_target_properties(Engine PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  POSITION_INDEPENDENT_CODE ON
)

# GameHost.exe (thin host)
add_executable(GameHost src/host/GameHost.cpp)
target_link_libraries(GameHost PRIVATE Engine)
target_compile_definitions(GameHost PRIVATE ENGINE_IMPORTS)

# EditorHost.exe (thin host)
add_executable(EditorHost src/host/EditorHost.cpp)
target_link_libraries(EditorHost PRIVATE Engine)
target_compile_definitions(EditorHost PRIVATE ENGINE_IMPORTS)

# Put all outputs in <build>/bin/<Config>/ (generator expression prevents
# multi-config generators from appending a second config subdir).
set_target_properties(Engine GameHost EditorHost PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
)

# Install Engine headers
install(DIRECTORY include/Engine/ DESTINATION include/Engine)
install(TARGETS Engine LIBRARY DESTINATION bin)
install(TARGETS GameHost EditorHost RUNTIME DESTINATION bin)
