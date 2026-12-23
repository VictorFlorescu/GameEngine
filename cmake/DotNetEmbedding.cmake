# Finds the .NET 8 hostfxr/nethost headers + lib and enables C# scripting for a target.
# Usage: engine_enable_dotnet(Engine)

function(engine_enable_dotnet target)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_dotnet_arch win-x64)
  else()
    set(_dotnet_arch win-x86)
  endif()
  file(GLOB _dotnet_dirs
    "$ENV{ProgramFiles}/dotnet/packs/Microsoft.NETCore.App.Host.${_dotnet_arch}/8.0.*/runtimes/${_dotnet_arch}/native")
  list(SORT _dotnet_dirs)
  list(GET _dotnet_dirs -1 _dotnet_native)
  if(NOT EXISTS "${_dotnet_native}/nethost.lib" OR NOT EXISTS "${_dotnet_native}/hostfxr.h")
    message(WARNING ".NET 8 hostfxr not found. Scripting will be disabled.")
    return()
  endif()

  target_include_directories(${target} PRIVATE "${_dotnet_native}")
  target_link_libraries(${target} PRIVATE "${_dotnet_native}/nethost.lib")
  target_compile_definitions(${target} PRIVATE ENGINE_SCRIPTING_ENABLED)

  target_sources(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/DotNetHost.cpp")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/Scripting.cpp")
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/scripting/Scripting.cpp")
  endif()

  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${_dotnet_native}/nethost.dll" "$<TARGET_FILE_DIR:${target}>/nethost.dll")

  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/bin/$<CONFIG>/Engine.runtimeconfig.json"
    INPUT "${CMAKE_CURRENT_SOURCE_DIR}/runtime/Engine.runtimeconfig.json")
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${_dotnet_native}/nethost.dll" "$<TARGET_FILE_DIR:${target}>/nethost.dll")

  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/bin/$<CONFIG>/Engine.deps.json"
    INPUT "${CMAKE_CURRENT_SOURCE_DIR}/runtime/Engine.deps.json")
endfunction()
