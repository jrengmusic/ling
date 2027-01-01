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

cmake_minimum_required (VERSION 3.20)
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project (language LANGUAGES CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)
set (CMAKE_BUILD_TYPE Release CACHE STRING "")
set (CMAKE_CXX_VISIBILITY_PRESET hidden)
set (CMAKE_VISIBILITY_INLINES_HIDDEN ON)

add_library (language SHARED Source/language.cpp)
target_include_directories (language PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated ${CMAKE_CURRENT_SOURCE_DIR}/../core/Source ${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/document)

if (APPLE)
    target_link_libraries (language PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Builds/language/core/liblanguageCore.a" "-framework Cocoa" "-framework Foundation" "-framework IOKit" "-framework Security" "-framework QuartzCore" "-framework CoreServices")
elseif (WIN32)
    target_compile_definitions (language PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries (language PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Builds/language/core/languageCore.lib" advapi32 shell32 ole32 version ws2_32 iphlpapi user32 dbghelp)
else ()
    target_link_libraries (language PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Builds/language/core/liblanguageCore.a" dl pthread)
endif ()

# ==============================================================================
# POST BUILD — pack
# ==============================================================================

if(APPLE)
    set(CAST_PACK_folder "../../Source/languages/macOS")
elseif(WIN32)
    set(CAST_PACK_folder "../../Source/languages/Windows")
else()
    set(CAST_PACK_folder "")
endif()
if(APPLE)
    set(CAST_PACK_format "zip")
elseif(WIN32)
    set(CAST_PACK_format "zip")
else()
    set(CAST_PACK_format "")
endif()

get_filename_component(CAST_PACK_NAME "${CMAKE_SOURCE_DIR}" NAME)
set(CAST_PACK_ARCHIVE "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}/${CAST_PACK_NAME}.${CAST_PACK_format}")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cast --pack "${CAST_PACK_ARCHIVE}" "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_SOURCE_DIR}/cast/construction.md"
    COMMENT "CAST: pack ${CAST_PACK_ARCHIVE}"
    VERBATIM
    USES_TERMINAL
)
