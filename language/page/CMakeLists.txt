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

project (page LANGUAGES C CXX)

find_program(CAST_CCACHE ccache NO_CACHE REQUIRED)
get_property(CAST_LANGUAGES GLOBAL PROPERTY ENABLED_LANGUAGES)

foreach(CAST_LANGUAGE ${CAST_LANGUAGES})
    set(CMAKE_${CAST_LANGUAGE}_COMPILER_LAUNCHER "${CAST_CCACHE}")
endforeach()

set (CAST_JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../../JUCE")
set (CAST_USER_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam")
set (CAST_JUCE_VERSION 8.0.17)

find_package(Git REQUIRED)

set(CAST_JUCE_PATCHES
"${CAST_USER_MODULE_PATH}/patch/juce-cached-image-factory-hook.patch"       # External CachedComponentImage factory
"${CAST_USER_MODULE_PATH}/patch/juce-direct2d-helpers-visibility-hook.patch"# Direct2D helpers visibility gate
"${CAST_USER_MODULE_PATH}/patch/juce-image-subsection-hook.patch"           # Root image, subsection bounds, and virtual ImagePixelData listener hooks
"${CAST_USER_MODULE_PATH}/patch/juce-vulkan-engine-hook.patch"              # External graphics context factory for Vulkan; HWNDComponentPeer skips Win32 WS_EX_LAYERED while externalContextFactory is active and restores layered state on fallback to the default renderer; invalidates and validates with RDW_NOCHILDREN so child windows keep their pending paint
"${CAST_USER_MODULE_PATH}/patch/juce-paint-update-rect-hook.patch"          # OS dirty rectangle before native paint; applies after juce-vulkan-engine-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-attributed-text-hook.patch"            # Attributed text virtual on LowLevelGraphicsContext; applies after juce-vulkan-engine-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-adhoc-sign-hook.patch"                 # No ad-hoc signature on the VST3 bundle
"${CAST_USER_MODULE_PATH}/patch/juce-display-changed-hook.patch"            # Callback after refresh() finds a display change
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-transparency-hook.patch"        # Plugin editor wrappers (VST2, VST3) transparent when the host is END; host plugin windows transparent; applies after juce-vulkan-engine-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-key-pressed-hook.patch"                # Host key press callback before a peer's components; applies after juce-plugin-transparency-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-host-type-hook.patch"           # END registered as a known PluginHostType host: HostType END, isEND(), description, host file name detection
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-window-focus-hook.patch"        # VST2 host plugin windows take keyboard focus and hand focus to the native plugin view (macOS first responder, Windows SetFocus, Linux XEmbedComponent), and AU host plugin windows make the plugin view first responder; HWNDComponentPeer treats a focused child HWND as focused and skips focus loss on child-HWND focus handoff; adds handleFocusLoss after SetFocus on Windows and clears mouseActivateFlags in WM_KILLFOCUS; applies after juce-plugin-transparency-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-mouse-event-hook.patch"                # Host mouse event callback before a peer's components; click grab only when no external mouse callback is set or the peer is focused; applies after juce-key-pressed-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-editor-once-hook.patch"         # VST2 plugin client opens the editor that effEditGetRect created, so the editor is built once; applies after juce-plugin-transparency-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-window-size-hook.patch"         # VST2 host child window takes the plugin's effEditGetRect size in physical pixels on Windows; applies after juce-plugin-transparency-hook.patch
"${CAST_USER_MODULE_PATH}/patch/juce-value-tree-synchroniser-hook.patch"    # Listener exclusion for ValueTree senders: juce_ValueTree.cpp, juce_ValueTree.h, juce_ValueTreeSynchroniser.cpp, juce_ValueTreeSynchroniser.h; child and remove-property senders take a listener to exclude; ValueTree gains removePropertyExcludingListener, addChildExcludingListener, removeChildExcludingListener, moveChildExcludingListener; ValueTreeSynchroniser gains applyChange that excludes itself
"${CAST_USER_MODULE_PATH}/patch/juce-posix-file-hook.patch"                 # POSIX file, link, folder, home and CPU-count functions on macOS when JUCE_USE_FOUNDATION=0: juce_Files_mac.mm, juce_Network_mac.mm, juce_Strings_mac.mm, juce_SystemStats_mac.mm, juce_Threads_mac.mm, juce_core.h; read-only maps of MemoryMappedFile that give no fault when JUCE_USE_RESILIENT_MAPPING=1: juce_SharedCode_posix.h
"${CAST_USER_MODULE_PATH}/patch/juce-sha256-hook.patch"                     # SHA-256 on the ARMv8 hash instructions.
"${CAST_USER_MODULE_PATH}/patch/juce-posix-event-hook.patch"                # JUCE's POSIX message loop on macOS when JUCE_USE_FOUNDATION=0 and juce_gui_basics is not linked: juce_events.h, juce_events.cpp, juce_MessageManager.cpp, juce_ApplicationBase.cpp, juce_ScopedLowPowerModeDisabler.cpp, juce_Memory.h, juce_SharedCode_posix.h
"${CAST_USER_MODULE_PATH}/patch/juce-child-process-hook.patch"              # ChildProcessManager singleton defined in its .cpp, so that a translation unit that includes juce_events.h has no initializer: juce_ChildProcessManager.h, juce_ChildProcessManager.cpp
)

if(WIN32)
    set(CAST_JUCE_CACHE_DIR "$ENV{LOCALAPPDATA}/cast/juce")
else()
    set(CAST_JUCE_CACHE_DIR "$ENV{HOME}/.cache/cast/juce")
endif()

set(CAST_JUCE_PATCH_SET_CONCAT "${CAST_JUCE_VERSION}")
foreach(CAST_JUCE_PATCH ${CAST_JUCE_PATCHES})
    file(READ "${CAST_JUCE_PATCH}" CAST_JUCE_PATCH_CONTENT)
    string(APPEND CAST_JUCE_PATCH_SET_CONCAT "${CAST_JUCE_PATCH_CONTENT}")
endforeach()

set(CAST_JUCE_PATCH_SET_CONCAT_FILE "${CMAKE_BINARY_DIR}/cast_juce_patch_set_concat.tmp")
file(WRITE "${CAST_JUCE_PATCH_SET_CONCAT_FILE}" "${CAST_JUCE_PATCH_SET_CONCAT}")
file(SHA256 "${CAST_JUCE_PATCH_SET_CONCAT_FILE}" CAST_JUCE_PATCH_SET_HASH)
file(REMOVE "${CAST_JUCE_PATCH_SET_CONCAT_FILE}")

set(CAST_PATCHED_JUCE_PATH "${CAST_JUCE_CACHE_DIR}/${CAST_JUCE_PATCH_SET_HASH}")
set(CAST_JUCE_PATCH_STAMP_FILE "${CAST_PATCHED_JUCE_PATH}/.patch-stamp")

if(NOT EXISTS "${CAST_JUCE_PATCH_STAMP_FILE}")
    message(STATUS "CAST: patching JUCE into ${CAST_PATCHED_JUCE_PATH}")

    if(EXISTS "${CAST_PATCHED_JUCE_PATH}")
        file(REMOVE_RECURSE "${CAST_PATCHED_JUCE_PATH}")
    endif()

    file(REAL_PATH "${CAST_JUCE_PATH}" CAST_JUCE_PATH)

    file(COPY "${CAST_JUCE_PATH}/"
        DESTINATION "${CAST_PATCHED_JUCE_PATH}"
        PATTERN ".git" EXCLUDE
        PATTERN "docs" EXCLUDE
        PATTERN "DOCS.html" EXCLUDE
    )

    foreach(CAST_JUCE_PATCH ${CAST_JUCE_PATCHES})
        get_filename_component(CAST_JUCE_PATCH_NAME "${CAST_JUCE_PATCH}" NAME)

        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --check --ignore-whitespace "${CAST_JUCE_PATCH}"
            WORKING_DIRECTORY "${CAST_PATCHED_JUCE_PATH}"
            RESULT_VARIABLE CAST_JUCE_PATCH_CHECK_RESULT
            ERROR_VARIABLE CAST_JUCE_PATCH_CHECK_ERROR
        )
        if(NOT CAST_JUCE_PATCH_CHECK_RESULT EQUAL 0)
            message(FATAL_ERROR "CAST: JUCE patch failed --check: ${CAST_JUCE_PATCH_NAME}\n${CAST_JUCE_PATCH_CHECK_ERROR}")
        endif()

        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace "${CAST_JUCE_PATCH}"
            WORKING_DIRECTORY "${CAST_PATCHED_JUCE_PATH}"
            RESULT_VARIABLE CAST_JUCE_PATCH_RESULT
            ERROR_VARIABLE CAST_JUCE_PATCH_ERROR
        )
        if(NOT CAST_JUCE_PATCH_RESULT EQUAL 0)
            message(FATAL_ERROR "CAST: JUCE patch failed to apply: ${CAST_JUCE_PATCH_NAME}\n${CAST_JUCE_PATCH_ERROR}")
        endif()
    endforeach()

    file(WRITE "${CAST_JUCE_PATCH_STAMP_FILE}" "${CAST_JUCE_PATCH_SET_HASH}")
endif()

set(CAST_JUCE_PATH "${CAST_PATCHED_JUCE_PATH}")

set(CAST_JUCE_PATCH_SET_STAMP_FILE "${CMAKE_BINARY_DIR}/cast_juce_patch_set")

if(EXISTS "${CAST_JUCE_PATCH_SET_STAMP_FILE}")
    file(READ "${CAST_JUCE_PATCH_SET_STAMP_FILE}" CAST_BUILT_JUCE_PATCH_SET_HASH)
endif()

if(NOT "${CAST_BUILT_JUCE_PATCH_SET_HASH}" STREQUAL "${CAST_JUCE_PATCH_SET_HASH}")
    file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/JUCE" "${CMAKE_BINARY_DIR}/vst3_helpers")
    file(WRITE "${CAST_JUCE_PATCH_SET_STAMP_FILE}" "${CAST_JUCE_PATCH_SET_HASH}")
endif()

add_subdirectory("${CAST_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")

get_directory_property(CAST_FOUND_JUCE_VERSION DIRECTORY "${CAST_JUCE_PATH}" DEFINITION JUCE_VERSION)

if(NOT CAST_FOUND_JUCE_VERSION VERSION_EQUAL CAST_JUCE_VERSION)
    message(FATAL_ERROR "CAST: JUCE ${CAST_FOUND_JUCE_VERSION} found, ${CAST_JUCE_VERSION} required — exact match")
endif()

message(STATUS "CAST: JUCE ${CAST_FOUND_JUCE_VERSION} patched at ${CAST_JUCE_PATH}")

set (CAST_USER_MODULES
jam_core
jam_document
jam_markdown
jam_freetype
jam_graphics
jam_data_structures
jam_web
jam_style
jam_gui
jam_mermaid_diagram
jam_markdown_graphics
jam_terminal
jam_tui
)

foreach (CAST_MODULE ${CAST_USER_MODULES})
    juce_add_module ("${CAST_USER_MODULE_PATH}/${CAST_MODULE}")
endforeach ()

file (GLOB CAST_JAM_SVG "${CAST_USER_MODULE_PATH}/resources/svg/*.svg")
juce_add_binary_data (pageData NAMESPACE "BinaryData" SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/page/style.css page.css ${CAST_JAM_SVG})
set_target_properties (pageData PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library (page SHARED Source/page.cpp)

set (CAST_COMPILE_DEFINITIONS
DONT_SET_USING_JUCE_NAMESPACE=1
JUCE_DONT_DECLARE_PROJECTINFO=1
JUCE_STRICT_REFCOUNTEDPOINTER=1
JUCE_WEB_BROWSER=0
JUCE_USE_CURL=0
"$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>"
"$<$<PLATFORM_ID:Windows>:NOMINMAX=1>"
"$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>"
"$<$<PLATFORM_ID:Windows>:JUCE_CORE_INCLUDE_NATIVE_HEADERS=1>"
"$<$<PLATFORM_ID:Windows>:JUCE_GRAPHICS_INCLUDE_DIRECT2D_HELPERS=1>"
"$<$<PLATFORM_ID:Windows>:JUCE_CORE_INCLUDE_COM_SMART_PTR=1>"
HAVE_FREETYPE
"$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>"
)

target_compile_definitions (page PRIVATE ${CAST_COMPILE_DEFINITIONS})
target_include_directories (page PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated "${CAST_USER_MODULE_PATH}" "${CAST_USER_MODULE_PATH}/jam_freetype/freetype/include" "${CAST_JUCE_PATH}/modules/juce_graphics/fonts/harfbuzz")
target_link_libraries (page PRIVATE
    ${CAST_USER_MODULES}
    pageData
    juce::juce_recommended_config_flags
)

if(MSVC)
    set_source_files_properties(
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.cpp"
        PROPERTIES COMPILE_FLAGS "/wd4005 /wd4804"
    )
else()
    set_source_files_properties(
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.cpp"
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.mm"
        PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined"
    )
endif()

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
    COMMAND cast --pack "${CAST_PACK_ARCHIVE}" "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_SOURCE_DIR}/gfx.css" "${CMAKE_SOURCE_DIR}/ansi.css"
    COMMENT "CAST: pack ${CAST_PACK_ARCHIVE}"
    VERBATIM
    USES_TERMINAL
)
