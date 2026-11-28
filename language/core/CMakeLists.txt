#[[*****************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
******************************************************************************]]

cmake_minimum_required (VERSION 3.25)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)
set (CMAKE_BUILD_TYPE Release CACHE STRING "")
set (CMAKE_C_VISIBILITY_PRESET hidden)
set (CMAKE_CXX_VISIBILITY_PRESET hidden)
set (CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set (CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

project (languageCore LANGUAGES C CXX)

set (jucePath "${CMAKE_CURRENT_SOURCE_DIR}/../../../../JUCE")

add_subdirectory ("${jucePath}" "${CMAKE_BINARY_DIR}/JUCE")
juce_add_module ("${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core")
juce_add_module ("${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_subprocess")

add_library (languageCore STATIC Source/ling_LanguageCore.cpp)
target_include_directories (languageCore PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated ${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/document "${jucePath}/modules/juce_graphics/fonts/harfbuzz")
target_link_libraries (languageCore PRIVATE jam_core jam_subprocess)

# ==============================================================================
# POST BUILD — pack
# ==============================================================================

if(APPLE)
    set(CAST_PACK_folder "../../Source/languages/macOS")
elseif(WIN32)
    set(CAST_PACK_folder "../../Source/languages/Windows")
endif()
if(APPLE)
    set(CAST_PACK_format "zip")
elseif(WIN32)
    set(CAST_PACK_format "zip")
endif()
if(APPLE)
    set(CAST_PACK_platform "macOS")
elseif(WIN32)
    set(CAST_PACK_platform "Windows")
endif()

get_filename_component(CAST_PACK_NAME "${CMAKE_SOURCE_DIR}" NAME)
set(CAST_PACK_ARCHIVE "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}/${CAST_PACK_NAME}.${CAST_PACK_format}")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cast --pack "${CAST_PACK_ARCHIVE}" "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_SOURCE_DIR}/Source/ling_LanguageCore.h"
    COMMENT "CAST: pack ${CAST_PACK_ARCHIVE}"
    VERBATIM
    USES_TERMINAL
)
