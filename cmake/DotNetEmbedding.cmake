# Finds the .NET 8 hostfxr/nethost libraries and enables C# scripting for a target.
# Usage: engine_enable_dotnet(Engine)

function(engine_enable_dotnet target)
  find_path(HOSTFXR_INCLUDE_DIR hostfxr.h
    PATHS "$ENV{ProgramFiles}/dotnet/host/fxr" "$ENV{ProgramFiles}/dotnet/sdk"
    PATH_SUFFIXES "8.0.*"
  )
  find_library(HOSTFXR_LIBRARY nethost
    PATHS "$ENV{ProgramFiles}/dotnet/host/fxr" "$ENV{ProgramFiles}/dotnet/sdk"
    PATH_SUFFIXES "8.0.*"
  )
  if(NOT HOSTFXR_INCLUDE_DIR OR NOT HOSTFXR_LIBRARY)
    message(WARNING ".NET 8 hostfxr not found. Scripting will be disabled.")
    return()
  endif()
  target_include_directories(${target} PRIVATE ${HOSTFXR_INCLUDE_DIR})
  target_link_libraries(${target} PRIVATE ${HOSTFXR_LIBRARY})
  target_compile_definitions(${target} PRIVATE ENGINE_SCRIPTING_ENABLED)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/runtime/Engine.runtimeconfig.json
    ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/Engine.runtimeconfig.json COPYONLY)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/runtime/Engine.deps.json
    ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/Engine.deps.json COPYONLY)
endfunction()
