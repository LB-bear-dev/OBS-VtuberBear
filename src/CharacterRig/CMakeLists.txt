add_library(CharacterRig STATIC)
add_library(VTuberBear::CharacterRig ALIAS CharacterRig)

target_sources(
  CharacterRig
  PRIVATE
    Attribute.cpp
    Attribute.h
    CharacterFile.cpp
    CharacterFile.h
    Condition.cpp
    Condition.h
    PathRules.cpp
    PathRules.h
    NamedList.h
    Rig.cpp
    Rig.h
    Style.cpp
    Style.h
)

target_include_directories(CharacterRig PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")

target_link_libraries(CharacterRig PUBLIC box2d::box2d glaze::glaze VTuberBear::CharacterControlCore PRIVATE OBS::libobs)

target_compile_options(
  CharacterRig
  PRIVATE /sdl /w34062 $<$<NOT:$<CONFIG:Debug>>:/guard:cf> $<$<NOT:$<CONFIG:Debug>>:/guard:ehcont>
)

set_target_properties(CharacterRig PROPERTIES CXX_STANDARD 23 FOLDER deps)
