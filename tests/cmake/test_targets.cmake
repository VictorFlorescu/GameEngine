# Verifies Phase 0 targets exist and have the right types.

if(NOT TARGET Engine)
  message(FATAL_ERROR "Engine target not found")
endif()
if(NOT TARGET GameHost)
  message(FATAL_ERROR "GameHost target not found")
endif()
if(NOT TARGET EditorHost)
  message(FATAL_ERROR "EditorHost target not found")
endif()

get_target_property(engine_type Engine TYPE)
if(NOT engine_type STREQUAL "SHARED_LIBRARY")
  message(FATAL_ERROR "Engine is not SHARED_LIBRARY: ${engine_type}")
endif()

get_target_property(gamehost_type GameHost TYPE)
if(NOT gamehost_type STREQUAL "EXECUTABLE")
  message(FATAL_ERROR "GameHost is not EXECUTABLE: ${gamehost_type}")
endif()

get_target_property(editorhost_type EditorHost TYPE)
if(NOT editorhost_type STREQUAL "EXECUTABLE")
  message(FATAL_ERROR "EditorHost is not EXECUTABLE: ${editorhost_type}")
endif()

message(STATUS "All targets verified")
