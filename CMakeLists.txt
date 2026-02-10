cmake_minimum_required(VERSION 3.16...3.28)

project(obs-alpha-packer VERSION 1.5.1)

set(PLUGIN_NAME "obs-alpha-packer")

# Get current year for copyright
string(TIMESTAMP CURRENT_YEAR "%Y")

# Enable C++17 for Qt
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt6 (optional for Dock panel)
find_package(Qt6 COMPONENTS Widgets QUIET)

if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    message(STATUS "Qt6 found - Dock panel will be built")
else()
    message(WARNING
        "Qt6 not found - Dock panel will NOT be built.\n"
        "To enable the Dock panel, install Qt6:\n"
        "  macOS: brew install qt@6\n"
        "  Then re-run cmake with: -DCMAKE_PREFIX_PATH=$(brew --prefix qt@6)")
endif()

# Determine platform
if(APPLE)
    set(OS_MACOS TRUE)
elseif(WIN32)
    set(OS_WINDOWS TRUE)
else()
    set(OS_LINUX TRUE)
endif()

# ============================================================================
# Find OBS
# ============================================================================

if(NOT OBS_SOURCE_DIR)
    if(OS_MACOS)
        # macOS: Look for OBS.app and OBS SDK
        set(OBS_APP_PATH "/Applications/OBS.app" CACHE PATH "Path to OBS.app")
        set(OBS_SDK_PATH "" CACHE PATH "Path to OBS SDK (obs-studio source)")

        # Try to find headers in framework first
        if(EXISTS "${OBS_APP_PATH}/Contents/Frameworks/libobs.framework/Headers")
            set(OBS_INCLUDE_DIR "${OBS_APP_PATH}/Contents/Frameworks/libobs.framework/Headers")
        # Then try OBS SDK path
        elseif(OBS_SDK_PATH AND EXISTS "${OBS_SDK_PATH}/libobs")
            set(OBS_INCLUDE_DIR "${OBS_SDK_PATH}/libobs")
        # Auto-detect SDK in same directory
        elseif(EXISTS "${CMAKE_SOURCE_DIR}/../obs-studio-sdk/libobs")
            set(OBS_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/../obs-studio-sdk/libobs")
        endif()

        # Library is always in OBS.app
        if(EXISTS "${OBS_APP_PATH}/Contents/Frameworks")
            set(OBS_LIB_DIR "${OBS_APP_PATH}/Contents/Frameworks")
        endif()
    elseif(OS_WINDOWS)
        # Windows: Look for OBS installation or build directory
        set(OBS_DIR "" CACHE PATH "Path to OBS installation or build directory")

        if(OBS_DIR)
            # Check if it's an installed OBS
            if(EXISTS "${OBS_DIR}/include/obs")
                set(OBS_INCLUDE_DIR "${OBS_DIR}/include")
                set(OBS_LIB_DIR "${OBS_DIR}/lib")
                # OBS 30+ uses bin/ instead of bin/64bit/
                if(EXISTS "${OBS_DIR}/bin/64bit")
                    set(OBS_BIN_DIR "${OBS_DIR}/bin/64bit")
                elseif(EXISTS "${OBS_DIR}/bin")
                    set(OBS_BIN_DIR "${OBS_DIR}/bin")
                endif()
            # Check if it's OBS source build
            elseif(EXISTS "${OBS_DIR}/libobs")
                set(OBS_INCLUDE_DIR "${OBS_DIR}/libobs")
                set(OBS_LIB_DIR "${OBS_DIR}/build/libobs/Release")
                if(EXISTS "${OBS_DIR}/build/rundir/Release/bin/64bit")
                    set(OBS_BIN_DIR "${OBS_DIR}/build/rundir/Release/bin/64bit")
                elseif(EXISTS "${OBS_DIR}/build/rundir/Release/bin")
                    set(OBS_BIN_DIR "${OBS_DIR}/build/rundir/Release/bin")
                endif()
            endif()
        else()
            # Try common installation paths
            set(_obs_paths
                "C:/Program Files/obs-studio"
                "$ENV{ProgramFiles}/obs-studio"
            )
            foreach(_path ${_obs_paths})
                if(EXISTS "${_path}/include/obs")
                    set(OBS_INCLUDE_DIR "${_path}/include")
                    set(OBS_LIB_DIR "${_path}/lib")
                    # OBS 30+ uses bin/ instead of bin/64bit/
                    if(EXISTS "${_path}/bin/64bit")
                        set(OBS_BIN_DIR "${_path}/bin/64bit")
                    elseif(EXISTS "${_path}/bin")
                        set(OBS_BIN_DIR "${_path}/bin")
                    endif()
                    break()
                endif()
            endforeach()
        endif()
    endif()

    if(OBS_INCLUDE_DIR)
        set(OBS_INCLUDE_DIR "${OBS_INCLUDE_DIR}" CACHE PATH "OBS include directory")
    endif()
    if(OBS_LIB_DIR)
        set(OBS_LIB_DIR "${OBS_LIB_DIR}" CACHE PATH "OBS library directory")
    endif()
endif()

# ============================================================================
# Create Plugin Library
# ============================================================================

add_library(${PLUGIN_NAME} MODULE
    src/alpha-packer.c
)

# Add Dock panel sources if Qt6 is available
if(Qt6_FOUND)
    target_sources(${PLUGIN_NAME} PRIVATE
        src/alpha-packer-dock.cpp
        src/alpha-packer-dock.hpp
    )
    target_compile_definitions(${PLUGIN_NAME} PRIVATE ALPHA_PACKER_HAS_DOCK=1)
endif()

target_compile_definitions(${PLUGIN_NAME} PRIVATE
    PLUGIN_VERSION="${PROJECT_VERSION}"
)

# C11 standard for C, C++17 for C++
set_target_properties(${PLUGIN_NAME} PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    PREFIX ""
)

# Link Qt6 (only use for include paths on macOS, full link on other platforms)
if(Qt6_FOUND)
    if(OS_MACOS)
        # On macOS, only use Qt6 for compilation (headers and MOC)
        # Link against OBS's bundled Qt at runtime
        target_include_directories(${PLUGIN_NAME} PRIVATE
            $<TARGET_PROPERTY:Qt6::Widgets,INTERFACE_INCLUDE_DIRECTORIES>
        )
    else()
        target_link_libraries(${PLUGIN_NAME} PRIVATE Qt6::Widgets)
    endif()
endif()

# ============================================================================
# Platform-specific Configuration
# ============================================================================

if(OBS_SOURCE_DIR)
    # Building within OBS source tree
    target_link_libraries(${PLUGIN_NAME} PRIVATE OBS::libobs OBS::obs-frontend-api)
else()
    # Standalone build
    if(NOT EXISTS "${OBS_INCLUDE_DIR}")
        message(FATAL_ERROR
            "OBS include directory not found.\n"
            "Please set:\n"
            "  - macOS: OBS_APP_PATH (e.g., /Applications/OBS.app)\n"
            "  - Windows: OBS_DIR (e.g., C:/Program Files/obs-studio)")
    endif()

    target_include_directories(${PLUGIN_NAME} PRIVATE
        "${OBS_INCLUDE_DIR}"
        "${OBS_INCLUDE_DIR}/obs"
        "${CMAKE_SOURCE_DIR}/../obs-studio-sdk/UI/obs-frontend-api"
        "${CMAKE_SOURCE_DIR}/../obs-studio-sdk/libobs"
    )

    if(OS_MACOS)
        # Verify OBS_LIB_DIR exists
        if(NOT EXISTS "${OBS_LIB_DIR}")
            message(FATAL_ERROR
                "OBS Frameworks directory not found at: ${OBS_LIB_DIR}\n"
                "Please set OBS_APP_PATH to a valid OBS.app location")
        endif()

        # macOS: Link against libobs and frontend API
        target_link_libraries(${PLUGIN_NAME} PRIVATE
            "-F${OBS_LIB_DIR}"
            "-framework libobs"
            "${OBS_LIB_DIR}/obs-frontend-api.dylib"
        )

        # Link Qt frameworks only if Qt6 is found
        if(Qt6_FOUND)
            target_link_libraries(${PLUGIN_NAME} PRIVATE
                "-framework QtWidgets"
                "-framework QtGui"
                "-framework QtCore"
            )
        endif()

        # Set bundle properties
        set_target_properties(${PLUGIN_NAME} PROPERTIES
            BUNDLE TRUE
            BUNDLE_EXTENSION "plugin"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/cmake/macos/Info.plist.in"
            MACOSX_BUNDLE_BUNDLE_NAME "${PLUGIN_NAME}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.github.obs-alpha-packer"
        )

    elseif(OS_WINDOWS)
        # Windows: Link against obs.lib and obs-frontend-api.lib
        find_library(OBS_LIB obs
            PATHS "${OBS_LIB_DIR}"
            NO_DEFAULT_PATH
        )

        find_library(OBS_FRONTEND_LIB obs-frontend-api
            PATHS "${OBS_LIB_DIR}"
            NO_DEFAULT_PATH
        )

        if(NOT OBS_LIB)
            # Try to find in bin directory
            find_library(OBS_LIB obs
                PATHS "${OBS_BIN_DIR}"
                NO_DEFAULT_PATH
            )
        endif()

        if(NOT OBS_FRONTEND_LIB)
            find_library(OBS_FRONTEND_LIB obs-frontend-api
                PATHS "${OBS_BIN_DIR}"
                NO_DEFAULT_PATH
            )
        endif()

        if(OBS_LIB)
            target_link_libraries(${PLUGIN_NAME} PRIVATE "${OBS_LIB}")
        else()
            message(WARNING "obs.lib not found, linking may fail")
            target_link_libraries(${PLUGIN_NAME} PRIVATE obs)
        endif()

        if(OBS_FRONTEND_LIB)
            target_link_libraries(${PLUGIN_NAME} PRIVATE "${OBS_FRONTEND_LIB}")
        else()
            message(WARNING "obs-frontend-api.lib not found, linking may fail")
            target_link_libraries(${PLUGIN_NAME} PRIVATE obs-frontend-api)
        endif()

        # Windows-specific settings
        set_target_properties(${PLUGIN_NAME} PROPERTIES
            SUFFIX ".dll"
        )

        # MSVC settings
        if(MSVC)
            target_compile_options(${PLUGIN_NAME} PRIVATE
                /W3
                /wd4996  # Disable deprecation warnings
            )
        endif()
    endif()
endif()

# ============================================================================
# Installation
# ============================================================================

if(OS_MACOS)
    # macOS: Install into plugin bundle
    # Resources go directly into Contents/Resources/, NOT Contents/Resources/data/
    set(PLUGIN_RESOURCES_DIR "${PLUGIN_NAME}.plugin/Contents/Resources")

    install(TARGETS ${PLUGIN_NAME}
        BUNDLE DESTINATION "."
        LIBRARY DESTINATION "${PLUGIN_NAME}.plugin/Contents/MacOS"
    )

    install(FILES data/alpha-packer.effect
        DESTINATION "${PLUGIN_RESOURCES_DIR}"
    )

    install(DIRECTORY data/locale
        DESTINATION "${PLUGIN_RESOURCES_DIR}"
    )

    # Also copy data files during build (not just install)
    add_custom_command(TARGET ${PLUGIN_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/data/alpha-packer.effect"
            "$<TARGET_BUNDLE_CONTENT_DIR:${PLUGIN_NAME}>/Resources/alpha-packer.effect"
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_BUNDLE_CONTENT_DIR:${PLUGIN_NAME}>/Resources/locale"
        COMMENT "Copying plugin data files to bundle"
    )

    # Copy all locale files automatically
    file(GLOB LOCALE_FILES "${CMAKE_SOURCE_DIR}/data/locale/*.ini")
    foreach(LOCALE_FILE ${LOCALE_FILES})
        get_filename_component(LOCALE_NAME ${LOCALE_FILE} NAME)
        add_custom_command(TARGET ${PLUGIN_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LOCALE_FILE}"
                "$<TARGET_BUNDLE_CONTENT_DIR:${PLUGIN_NAME}>/Resources/locale/${LOCALE_NAME}"
        )
    endforeach()

elseif(OS_WINDOWS)
    # Windows: Install to obs-plugins structure
    set(PLUGIN_INSTALL_DIR "obs-plugins/64bit")
    set(PLUGIN_DATA_DIR "data/obs-plugins/${PLUGIN_NAME}")

    install(TARGETS ${PLUGIN_NAME}
        RUNTIME DESTINATION "${PLUGIN_INSTALL_DIR}"
        LIBRARY DESTINATION "${PLUGIN_INSTALL_DIR}"
    )

    install(FILES data/alpha-packer.effect
        DESTINATION "${PLUGIN_DATA_DIR}"
    )

    install(DIRECTORY data/locale
        DESTINATION "${PLUGIN_DATA_DIR}"
    )

else()
    # Linux
    install(TARGETS ${PLUGIN_NAME}
        LIBRARY DESTINATION "lib/obs-plugins"
    )

    install(FILES data/alpha-packer.effect
        DESTINATION "share/obs/obs-plugins/${PLUGIN_NAME}"
    )

    install(DIRECTORY data/locale
        DESTINATION "share/obs/obs-plugins/${PLUGIN_NAME}"
    )
endif()

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "=== OBS Alpha Packer Configuration ===")
message(STATUS "  Version:        ${PROJECT_VERSION}")
message(STATUS "  Platform:       ${CMAKE_SYSTEM_NAME}")
message(STATUS "  OBS Include:    ${OBS_INCLUDE_DIR}")
message(STATUS "  OBS Library:    ${OBS_LIB_DIR}")
message(STATUS "  Qt6 Found:      ${Qt6_FOUND}")
message(STATUS "  Build Type:     ${CMAKE_BUILD_TYPE}")
message(STATUS "  C Compiler:     ${CMAKE_C_COMPILER_ID}")
message(STATUS "  CXX Compiler:   ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Dock Panel:     ${Qt6_FOUND}")
message(STATUS "")
