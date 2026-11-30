add_library(CharacterControlCore INTERFACE)
add_library(VTuberBear::CharacterControlCore ALIAS CharacterControlCore)

target_sources(CharacterControlCore INTERFACE CoreTypes.h Messaging.h Overloaded.h WatchedFile.h)

target_include_directories(CharacterControlCore INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/..")

set_target_properties(CharacterControlCore PROPERTIES FOLDER deps)
