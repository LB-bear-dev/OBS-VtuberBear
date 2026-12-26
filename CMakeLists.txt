cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" OFF)
option(ENABLE_QT "Use Qt functionality" OFF)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

add_library(Psd::Psd STATIC IMPORTED)
set_target_properties(
  Psd::Psd
  PROPERTIES
    IMPORTED_CONFIGURATIONS "DEBUG;RELEASE"
    IMPORTED_LOCATION_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/Psd/Debug/Psd.lib"
    IMPORTED_LOCATION_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/Psd/Release/Psd.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/Psd/include"
)

add_library(DiscordBear::DiscordBear SHARED IMPORTED)
set_target_properties(
  DiscordBear::DiscordBear
  PROPERTIES
    IMPORTED_CONFIGURATIONS "DEBUG;RELEASE"
    IMPORTED_IMPLIB_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/DiscordBear/Debug/DiscordBear.lib"
    IMPORTED_IMPLIB_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/DiscordBear/Release/DiscordBear.lib"
    IMPORTED_LOCATION_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/DiscordBear/Debug/DiscordBear.dll"
    IMPORTED_LOCATION_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/DiscordBear/Release/DiscordBear.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/DiscordBear/include"
)

add_subdirectory(ThirdParty/glaze EXCLUDE_FROM_ALL)
add_subdirectory(ThirdParty/box2d EXCLUDE_FROM_ALL)
add_subdirectory(src/CharacterControlCore)
add_subdirectory(src/CharacterRig)

target_link_libraries(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    box2d::box2d
    DiscordBear::DiscordBear
    Psd::Psd
    VTuberBear::CharacterControlCore
    VTuberBear::CharacterRig
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_compile_definitions(
  ${CMAKE_PROJECT_NAME}
  PRIVATE QT_NO_DEBUG_STREAM QT_NO_VERSION_TAGGING PLUGIN_VERSION="${PLUGIN_VERSION}"
)

target_compile_options(
  ${CMAKE_PROJECT_NAME}
  PRIVATE /sdl /w34062 $<$<NOT:$<CONFIG:Debug>>:/guard:cf>
)

target_link_options(
  ${CMAKE_PROJECT_NAME}
  PRIVATE /CETCOMPAT /IGNORE:4099 $<$<NOT:$<CONFIG:Debug>>:/GUARD:CF>
)

set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES CXX_STANDARD 23)
target_precompile_headers(${CMAKE_PROJECT_NAME} PRIVATE src/PCH.h)

add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/rundir/$<CONFIG>"
  COMMAND
    "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:DiscordBear::DiscordBear>"
    "${CMAKE_CURRENT_BINARY_DIR}/rundir/$<CONFIG>"
  COMMENT "Copy DiscordBear to rundir"
  VERBATIM
)
install(IMPORTED_RUNTIME_ARTIFACTS DiscordBear::DiscordBear RUNTIME DESTINATION "${CMAKE_PROJECT_NAME}")

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/Characters/ActiveCharacters.cpp
    src/Characters/ActiveCharacters.h
    src/Characters/CharacterInstance.cpp
    src/Characters/CharacterInstance.h
    src/Characters/CharacterSource.h
    src/Characters/Seat.cpp
    src/Characters/Seat.h
    src/Editor/AttributeRow.cpp
    src/Editor/AttributeRow.h
    src/Editor/AttributeRow.ui
    src/Editor/AttributesPanel.cpp
    src/Editor/AttributesPanel.h
    src/Editor/AttributesPanel.ui
    src/Editor/CharacterEditor.cpp
    src/Editor/CharacterEditor.h
    src/Editor/CharacterEditorObj.cpp
    src/Editor/CharacterEditorObj.h
    src/Editor/CharacterEditorWindow.cpp
    src/Editor/CharacterEditorWindow.h
    src/Editor/CharacterEditorWindow.ui
    src/Editor/RigPanel.cpp
    src/Editor/RigPanel.h
    src/Editor/RigPanel.ui
    src/Editor/RigSlotsPanel.cpp
    src/Editor/RigSlotsPanel.h
    src/Editor/RigSlotsPanel.ui
    src/Editor/ScreenRenderWidget.cpp
    src/Editor/ScreenRenderWidget.h
    src/Editor/Strings.h
    src/Editor/StyleLayersPanel.cpp
    src/Editor/StyleLayersPanel.h
    src/Editor/StyleLayersPanel.ui
    src/Editor/StylesPanel.cpp
    src/Editor/StylesPanel.h
    src/Editor/StylesPanel.ui
    src/PCH.h
    src/plugin-macros.h
    src/plugin-main.cpp
    src/Render/WatchedImage.cpp
    src/Render/WatchedImage.h
)

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})

set(VTUBERBEAR_DEPLOY_DIR "" CACHE PATH "OBS plugins directory to copy the built plugin into")
set(VTUBERBEAR_OBS_EXE "" CACHE FILEPATH "obs64.exe to launch under the debugger")

if(VTUBERBEAR_DEPLOY_DIR)
  add_custom_command(
    TARGET ${CMAKE_PROJECT_NAME}
    POST_BUILD
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}" --config $<CONFIG> --prefix "${VTUBERBEAR_DEPLOY_DIR}"
    COMMENT "Deploy ${CMAKE_PROJECT_NAME} to ${VTUBERBEAR_DEPLOY_DIR}"
    VERBATIM
  )
endif()

if(VTUBERBEAR_OBS_EXE)
  cmake_path(GET VTUBERBEAR_OBS_EXE PARENT_PATH _obs_bin_dir)
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES
      VS_DEBUGGER_COMMAND "${VTUBERBEAR_OBS_EXE}"
      VS_DEBUGGER_WORKING_DIRECTORY "${_obs_bin_dir}"
      VS_DEBUGGER_COMMAND_ARGUMENTS "--disable-shutdown-check"
  )
endif()
