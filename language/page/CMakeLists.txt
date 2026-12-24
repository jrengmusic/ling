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
set (CMAKE_OBJCXX_STANDARD 17)
set (CMAKE_OBJCXX_STANDARD_REQUIRED ON)
set (CMAKE_OBJCXX_EXTENSIONS OFF)
set (CMAKE_BUILD_TYPE Release CACHE STRING "")
set (CMAKE_C_VISIBILITY_PRESET hidden)
set (CMAKE_CXX_VISIBILITY_PRESET hidden)
set (CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set (CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded$<$<CONFIG:Debug>:Debug>)
endif()

project (page LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

find_program(CAST_CCACHE ccache NO_CACHE REQUIRED)
get_property(CAST_LANGUAGES GLOBAL PROPERTY ENABLED_LANGUAGES)

foreach(CAST_LANGUAGE ${CAST_LANGUAGES})
    set(CMAKE_${CAST_LANGUAGE}_COMPILER_LAUNCHER "${CAST_CCACHE}")
endforeach()

set (CAST_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")

find_package(Threads REQUIRED)

add_library(jam_core INTERFACE)
file(GLOB _jam_mod_sources_jam_core CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_core/jam_core_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_core)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_core INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_core INTERFACE
    JAM_MODULE_AVAILABLE_jam_core=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_events INTERFACE)
file(GLOB _jam_mod_sources_jam_events CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_events/jam_events_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_events)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_events INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_events INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_events INTERFACE
    JAM_MODULE_AVAILABLE_jam_events=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_data_structures INTERFACE)
file(GLOB _jam_mod_sources_jam_data_structures CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_data_structures/jam_data_structures_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_data_structures)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_data_structures INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_data_structures INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_data_structures INTERFACE
    JAM_MODULE_AVAILABLE_jam_data_structures=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_document INTERFACE)
file(GLOB _jam_mod_sources_jam_document CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_document/jam_document_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_document)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_document INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_document INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_document INTERFACE
    JAM_MODULE_AVAILABLE_jam_document=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_web INTERFACE)
file(GLOB _jam_mod_sources_jam_web CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_web/jam_web_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_web)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_web INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_web INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_web INTERFACE
    JAM_MODULE_AVAILABLE_jam_web=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_style INTERFACE)
file(GLOB _jam_mod_sources_jam_style CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_style/jam_style_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_style)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_style INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_style INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_style INTERFACE
    JAM_MODULE_AVAILABLE_jam_style=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_markdown INTERFACE)
file(GLOB _jam_mod_sources_jam_markdown CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown/jam_markdown_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_markdown)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_markdown INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_markdown INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_markdown INTERFACE
    JAM_MODULE_AVAILABLE_jam_markdown=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_graphics INTERFACE)
file(GLOB _jam_mod_sources_jam_graphics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_graphics/jam_graphics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_graphics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_graphics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_graphics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_graphics INTERFACE
    JAM_MODULE_AVAILABLE_jam_graphics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_gui_basics INTERFACE)
file(GLOB _jam_mod_sources_jam_gui_basics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_gui_basics/jam_gui_basics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_gui_basics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_gui_basics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_gui_basics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_gui_basics INTERFACE
    JAM_MODULE_AVAILABLE_jam_gui_basics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_mermaid_diagram INTERFACE)
file(GLOB _jam_mod_sources_jam_mermaid_diagram CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_mermaid_diagram)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_mermaid_diagram INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_mermaid_diagram INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_mermaid_diagram INTERFACE
    JAM_MODULE_AVAILABLE_jam_mermaid_diagram=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_syntax_tree INTERFACE)
file(GLOB _jam_mod_sources_jam_syntax_tree CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_syntax_tree/jam_syntax_tree_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_syntax_tree)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_syntax_tree INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_syntax_tree INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_syntax_tree INTERFACE
    JAM_MODULE_AVAILABLE_jam_syntax_tree=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_terminal INTERFACE)
file(GLOB _jam_mod_sources_jam_terminal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_terminal/jam_terminal_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_terminal)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_terminal INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_terminal INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_terminal INTERFACE
    JAM_MODULE_AVAILABLE_jam_terminal=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_markdown_graphics INTERFACE)
file(GLOB _jam_mod_sources_jam_markdown_graphics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_markdown_graphics/jam_markdown_graphics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_markdown_graphics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_markdown_graphics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_markdown_graphics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_markdown_graphics INTERFACE
    JAM_MODULE_AVAILABLE_jam_markdown_graphics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_tui INTERFACE)
file(GLOB _jam_mod_sources_jam_tui CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/jam_tui_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_tui)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_tui INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_tui INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
target_compile_definitions(jam_tui INTERFACE
    JAM_MODULE_AVAILABLE_jam_tui=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)


target_link_libraries(jam_core              INTERFACE Threads::Threads)
target_link_libraries(jam_events            INTERFACE jam_core)
target_link_libraries(jam_data_structures   INTERFACE jam_core jam_events)
target_link_libraries(jam_document          INTERFACE jam_core)
target_link_libraries(jam_web               INTERFACE jam_core)
target_link_libraries(jam_style             INTERFACE jam_core)
target_link_libraries(jam_markdown          INTERFACE jam_core jam_document jam_web)
target_link_libraries(jam_graphics          INTERFACE jam_core jam_data_structures jam_events jam_style)
target_link_libraries(jam_gui_basics        INTERFACE jam_core jam_events jam_graphics jam_data_structures jam_style jam_document)
target_link_libraries(jam_mermaid_diagram   INTERFACE jam_core jam_document jam_web)
target_link_libraries(jam_syntax_tree       INTERFACE jam_core)
target_link_libraries(jam_terminal          INTERFACE jam_core jam_events jam_data_structures)
target_link_libraries(jam_markdown_graphics INTERFACE jam_core jam_document jam_graphics jam_gui_basics jam_markdown jam_mermaid_diagram jam_style jam_terminal)
target_link_libraries(jam_tui               INTERFACE jam_core jam_events jam_graphics jam_style jam_markdown jam_markdown_graphics jam_gui_basics jam_terminal)

if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "/wd4005 /wd4804")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nontrivial-memcall")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()

include("${CAST_MODULE_PATH}/generated/jam_Banner.cmake")

function(jam_link_module_libraries CAST_MODULE CAST_MODULE_FRAMEWORKS CAST_MODULE_WINDOWS_LIBS CAST_MODULE_LINUX_LIBS CAST_MODULE_SEARCH_PATHS)
    if(TARGET ${CAST_MODULE})
        string(REGEX MATCHALL "[^, \n]+" CAST_SEARCH_PATHS "${CAST_MODULE_SEARCH_PATHS}")
        list(TRANSFORM CAST_SEARCH_PATHS PREPEND "${CAST_MODULE_PATH}/${CAST_MODULE}/")
        target_include_directories(${CAST_MODULE} INTERFACE ${CAST_SEARCH_PATHS})

        if(APPLE)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_FRAMEWORKS}")
            list(TRANSFORM CAST_LIBRARIES PREPEND "-framework ")
        elseif(WIN32)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_WINDOWS_LIBS}")
        else()
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_LINUX_LIBS}")
        endif()

        target_link_libraries(${CAST_MODULE} INTERFACE ${CAST_LIBRARIES})
    endif()
endfunction()

jam_link_module_libraries(jam_animation              ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_basics           "Accelerate"                                                    ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_devices          "CoreAudio, CoreMIDI, AudioToolbox, CoreFoundation, Foundation" "ole32 winmm avrt ksuser dxguid"                                                           ""       "../sdk/ASIO")
jam_link_module_libraries(jam_audio_processors       "AudioToolbox, CoreFoundation, Cocoa"                           "user32"                                                                                   "dl"     "../sdk/CLAP ../sdk/VST2 ../sdk/VST3")
jam_link_module_libraries(jam_audio_utils            "CoreAudioKit, DiscRecording"                                   "ole32 oleaut32"                                                                           ""       "")
jam_link_module_libraries(jam_core                   "CoreFoundation, CoreServices, IOKit, Security"                 "advapi32 shell32 ole32 version ws2_32 iphlpapi user32 dbghelp"                            ""       "")
jam_link_module_libraries(jam_cryptography           "Security"                                                      "bcrypt"                                                                                   ""       "")
jam_link_module_libraries(jam_data_structures        ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_debug                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_document               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_js                     ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_dsp                    "Accelerate"                                                    ""                                                                                         ""       "")
jam_link_module_libraries(jam_events                 "CoreFoundation, CoreServices"                                  "user32 ws2_32 shell32 ole32"                                                              ""       "")
jam_link_module_libraries(jam_finder                 ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_fuzzy                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_git                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_graphics               "CoreText, CoreFoundation, CoreGraphics, CoreVideo, ImageIO"    "d2d1 dwmapi dwrite windowscodecs shlwapi ole32 user32"                                    ""       "fonts/freetype/include fonts/harfbuzz unicode/sheenbidi/Headers image_formats/zlib")
jam_link_module_libraries(jam_gui_basics             "Cocoa, CoreGraphics, QuartzCore"                               "dwmapi user32 imm32 gdi32 shell32 comctl32 ole32 oleaut32 runtimeobject uiautomationcore" ""       "")
jam_link_module_libraries(jam_markdown               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_markdown_graphics      ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_mermaid_diagram        ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_model_context_protocol ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_opentype               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_pdf                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_plugin_client          "AudioToolbox, CoreAudio, CoreFoundation, Cocoa"                ""                                                                                         ""       "../sdk/CLAP ../sdk/VST2 ../sdk/VST3 ../sdk/AAX/Interfaces ../sdk/AAX/Interfaces/ACF")
jam_link_module_libraries(jam_profiler               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_style                  ""                                                              ""                                                                                         ""       ".")
jam_link_module_libraries(jam_syntax_tree            ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_terminal               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_tui                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_vulkan                 "Cocoa QuartzCore Metal IOSurface"                              "d3d11 dxgi dcomp"                                                                         "vulkan" "")
jam_link_module_libraries(jam_web                    ""                                                              ""                                                                                         ""       ".")
jam_link_module_libraries(jam_analytics              ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_formats          "AudioToolbox, CoreFoundation"                                  "mfplat mfreadwrite mfuuid ole32"                                                          ""       "")
jam_link_module_libraries(jam_box2d                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_gui_extra              "Cocoa, UserNotifications"                                      "shell32 ole32"                                                                            ""       "")
jam_link_module_libraries(jam_http                   "Foundation"                                                    "winhttp"                                                                                  ""       "")
jam_link_module_libraries(jam_json_filter            ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_midi_ci                ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_osc                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_oversampling           ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_video                  "AVFoundation, AVKit, CoreMedia, CoreVideo, QuartzCore"         "mf mfplat mfreadwrite mfuuid ole32 oleaut32"                                              ""       "")

file (GLOB CAST_JAM_SVG "${CAST_MODULE_PATH}/resources/svg/*.svg")
if(NOT CAST_EXECUTABLE)
    find_program(CAST_EXECUTABLE cast REQUIRED)
endif()
set(CAST_BINARY_DATA_DIR_pageData "${CMAKE_CURRENT_BINARY_DIR}/jam_binarydata_pageData")
add_custom_command(
    OUTPUT "${CAST_BINARY_DATA_DIR_pageData}/BinaryData.h" "${CAST_BINARY_DATA_DIR_pageData}/BinaryData.cpp"
    COMMAND "${CAST_EXECUTABLE}" --binary "${CAST_BINARY_DATA_DIR_pageData}" --namespace=BinaryData --header=BinaryData.h "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/page/style.css"
"${CMAKE_CURRENT_SOURCE_DIR}/page.css"
${CAST_JAM_SVG}
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/page/style.css"
"${CMAKE_CURRENT_SOURCE_DIR}/page.css"
${CAST_JAM_SVG}
    COMMENT "CAST: binary data (pageData)"
    VERBATIM
)
add_library(pageData STATIC "${CAST_BINARY_DATA_DIR_pageData}/BinaryData.cpp" "${CAST_BINARY_DATA_DIR_pageData}/BinaryData.h")
target_include_directories(pageData PUBLIC "${CAST_BINARY_DATA_DIR_pageData}")
set_target_properties (pageData PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library (page SHARED Source/page.cpp)

set (CAST_COMPILE_DEFINITIONS
"$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>"
"$<$<PLATFORM_ID:Windows>:NOMINMAX=1>"
"$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>"
HAVE_FREETYPE
"$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>"
JAM_BUILDING_SHARED_LIB=1
"$<$<CONFIG:Debug>:DEBUG=1;_DEBUG=1>"
"$<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>"
)

target_compile_definitions (page PRIVATE ${CAST_COMPILE_DEFINITIONS})
target_include_directories (page PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated "${CAST_MODULE_PATH}")

set(CAST_HEADER_MODULES_page
    jam_core
    jam_events
    jam_data_structures
    jam_document
    jam_web
    jam_style
    jam_markdown
    jam_graphics
    jam_gui_basics
    jam_mermaid_diagram
    jam_syntax_tree
    jam_terminal
    jam_markdown_graphics
    jam_tui
)
set(CAST_HEADER_DIRECTORY_page "${CMAKE_CURRENT_BINARY_DIR}/jam_header_page")
set(CAST_HEADER_INCLUDES_page "")
foreach(CAST_HEADER_MODULE IN LISTS CAST_HEADER_MODULES_page)
    string(APPEND CAST_HEADER_INCLUDES_page "#include <${CAST_HEADER_MODULE}/${CAST_HEADER_MODULE}.h>\n")
endforeach()
file(CONFIGURE
    OUTPUT "${CAST_HEADER_DIRECTORY_page}/jam.h"
    CONTENT "#pragma once\n\n${CAST_HEADER_INCLUDES_page}\n#if __has_include (<BinaryData.h>)\n#include <BinaryData.h>\n#endif\n"
    @ONLY
)
target_include_directories(page PRIVATE "${CAST_HEADER_DIRECTORY_page}")
target_precompile_headers(page PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<jam.h$<ANGLE-R>>")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(page PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
endif()

target_link_libraries (page PRIVATE
    jam_core
    jam_events
    jam_data_structures
    jam_document
    jam_web
    jam_style
    jam_markdown
    jam_graphics
    jam_gui_basics
    jam_mermaid_diagram
    jam_syntax_tree
    jam_terminal
    jam_markdown_graphics
    jam_tui
    pageData
)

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

get_filename_component(CAST_PACK_NAME "${CMAKE_SOURCE_DIR}" NAME)
set(CAST_PACK_ARCHIVE "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}/${CAST_PACK_NAME}.${CAST_PACK_format}")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cast --pack "${CAST_PACK_ARCHIVE}" "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_SOURCE_DIR}/gfx.css" "${CMAKE_SOURCE_DIR}/ansi.css"
    COMMENT "CAST: pack ${CAST_PACK_ARCHIVE}"
    VERBATIM
    USES_TERMINAL
)
