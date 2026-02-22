cmake_minimum_required(VERSION 3.16)

# audio component: EvoAudio - Audio capture and playback library
# Provides: audio_resampler, evo_audio
# Optional: Python bindings (_evo_audio)

project(audio VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# -------------------------------------------------------
# Options
# -------------------------------------------------------
option(AUDIO_BUILD_PYTHON "Build Python bindings" ON)
option(AUDIO_BUILD_EXAMPLES "Build examples" ON)
option(AUDIO_SHARED "Build as shared libraries" OFF)

# -------------------------------------------------------
# Detect build mode: standalone vs component
# -------------------------------------------------------
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(AUDIO_STANDALONE ON)
    message(STATUS "[audio] Standalone build mode")
else()
    set(AUDIO_STANDALONE OFF)
    message(STATUS "[audio] Component build mode")
endif()

# -------------------------------------------------------
# Find Dependencies
# -------------------------------------------------------
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(PORTAUDIO portaudio-2.0)
pkg_check_modules(SAMPLERATE samplerate)

# -------------------------------------------------------
# Resampler Library (no dependencies)
# -------------------------------------------------------
set(RESAMPLER_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resampler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resampler_rvv.cpp
)

if(AUDIO_SHARED)
    add_library(audio_resampler SHARED ${RESAMPLER_SOURCES})
else()
    add_library(audio_resampler STATIC ${RESAMPLER_SOURCES})
endif()

target_include_directories(audio_resampler
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/inc>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(audio_resampler PUBLIC Threads::Threads)

if(SAMPLERATE_FOUND)
    target_compile_definitions(audio_resampler PUBLIC USE_LIBSAMPLERATE)
    target_include_directories(audio_resampler PRIVATE ${SAMPLERATE_INCLUDE_DIRS})
    target_link_libraries(audio_resampler PUBLIC ${SAMPLERATE_LIBRARIES})
    target_link_directories(audio_resampler PUBLIC ${SAMPLERATE_LIBRARY_DIRS})
    message(STATUS "[audio] libsamplerate enabled")
endif()

# Namespace alias
add_library(components::audio_resampler ALIAS audio_resampler)

message(STATUS "[audio] audio_resampler enabled")

# -------------------------------------------------------
# EvoAudio Library (main API, requires PortAudio)
# -------------------------------------------------------
if(PORTAUDIO_FOUND)
    set(EVO_AUDIO_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/evo_audio.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/evo_audio_duplex.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_stream.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_duplex_stream.cpp
    )

    if(AUDIO_SHARED)
        add_library(evo_audio SHARED ${EVO_AUDIO_SOURCES})
    else()
        add_library(evo_audio STATIC ${EVO_AUDIO_SOURCES})
    endif()

    target_include_directories(evo_audio
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/inc>
            $<INSTALL_INTERFACE:include>
            ${PORTAUDIO_INCLUDE_DIRS}
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/inc/internal
    )

    target_link_libraries(evo_audio
        PUBLIC
            ${PORTAUDIO_LIBRARIES}
            Threads::Threads
    )
    target_link_directories(evo_audio PUBLIC ${PORTAUDIO_LIBRARY_DIRS})

    # Namespace alias
    add_library(components::evo_audio ALIAS evo_audio)

    message(STATUS "[audio] evo_audio enabled")
endif()

# -------------------------------------------------------
# Examples
# -------------------------------------------------------
if(AUDIO_BUILD_EXAMPLES AND PORTAUDIO_FOUND)
    add_executable(audio_demo
        ${CMAKE_CURRENT_SOURCE_DIR}/examples/audio_demo.cpp
    )

    target_link_libraries(audio_demo PRIVATE evo_audio)

    set_target_properties(audio_demo PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )

    message(STATUS "[audio] audio_demo enabled")
endif()

# -------------------------------------------------------
# Python Bindings (optional)
# -------------------------------------------------------
set(PYTHON_BINDINGS_ENABLED OFF)

if(AUDIO_BUILD_PYTHON AND PORTAUDIO_FOUND)
    find_package(Python3 COMPONENTS Interpreter Development QUIET)

    if(Python3_FOUND)
        find_package(pybind11 CONFIG QUIET)

        if(NOT pybind11_FOUND)
            execute_process(
                COMMAND ${Python3_EXECUTABLE} -m pybind11 --cmakedir
                OUTPUT_VARIABLE pybind11_pip_DIR
                OUTPUT_STRIP_TRAILING_WHITESPACE
                RESULT_VARIABLE pybind11_result
                ERROR_QUIET
            )
            if(pybind11_result EQUAL 0)
                set(pybind11_DIR ${pybind11_pip_DIR})
                find_package(pybind11 CONFIG QUIET)
            endif()
        endif()

        if(pybind11_FOUND)
            pybind11_add_module(_evo_audio
                ${CMAKE_CURRENT_SOURCE_DIR}/python/src/bindings.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/evo_audio.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/evo_audio_duplex.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_stream.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_duplex_stream.cpp
            )

            target_include_directories(_evo_audio PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/inc
                ${CMAKE_CURRENT_SOURCE_DIR}/inc/internal
                ${PORTAUDIO_INCLUDE_DIRS}
            )

            target_link_libraries(_evo_audio PRIVATE ${PORTAUDIO_LIBRARIES})
            target_link_directories(_evo_audio PRIVATE ${PORTAUDIO_LIBRARY_DIRS})

            set(PYTHON_BINDINGS_ENABLED ON)
            message(STATUS "[audio] Python bindings enabled (${Python3_EXECUTABLE})")
            execute_process(
                COMMAND ${Python3_EXECUTABLE} -c "import sysconfig; print(sysconfig.get_path('platlib'))"
                OUTPUT_VARIABLE PYTHON_SITE_PACKAGES
                OUTPUT_STRIP_TRAILING_WHITESPACE
            )
            add_custom_target(audio-install-python
                COMMAND ${CMAKE_COMMAND} -E remove_directory ${PYTHON_SITE_PACKAGES}/evo_audio
                COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/python/evo_audio ${PYTHON_SITE_PACKAGES}/evo_audio
                COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:_evo_audio> ${PYTHON_SITE_PACKAGES}/evo_audio/
                DEPENDS _evo_audio
                COMMENT "Installing evo_audio to ${PYTHON_SITE_PACKAGES}/evo_audio/"
            )
        else()
            message(STATUS "[audio] Python bindings disabled (pybind11 not found)")
        endif()
    else()
        message(STATUS "[audio] Python bindings disabled (Python3 not found)")
    endif()
endif()

# -------------------------------------------------------
# Install Targets
# -------------------------------------------------------

# Determine install destination based on build mode
if(AUDIO_STANDALONE)
    # Standalone: install to build/install or CMAKE_INSTALL_PREFIX
    set(AUDIO_INSTALL_LIBDIR lib)
    set(AUDIO_INSTALL_BINDIR bin)
    set(AUDIO_INSTALL_INCLUDEDIR include)
    set(AUDIO_INSTALL_PYTHONDIR lib/python)
else()
    # Component: use standard destinations (will go to output/sdk/)
    set(AUDIO_INSTALL_LIBDIR lib)
    set(AUDIO_INSTALL_BINDIR bin)
    set(AUDIO_INSTALL_INCLUDEDIR include)
    set(AUDIO_INSTALL_PYTHONDIR lib/python)
endif()

# Install resampler
install(
    TARGETS audio_resampler
    EXPORT ComponentsTargets
    ARCHIVE DESTINATION ${AUDIO_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${AUDIO_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${AUDIO_INSTALL_BINDIR}
)

install(
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/inc/audio_resampler_api.hpp
    DESTINATION ${AUDIO_INSTALL_INCLUDEDIR}
)

# Install evo_audio (if PortAudio available)
if(PORTAUDIO_FOUND)
    install(
        TARGETS evo_audio
        EXPORT ComponentsTargets
        ARCHIVE DESTINATION ${AUDIO_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${AUDIO_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${AUDIO_INSTALL_BINDIR}
    )

    install(
        FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/inc/audio_api.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/inc/audio_duplex_api.hpp
        DESTINATION ${AUDIO_INSTALL_INCLUDEDIR}
    )

    # Install example
    if(AUDIO_BUILD_EXAMPLES)
        install(
            TARGETS audio_demo
            RUNTIME DESTINATION ${AUDIO_INSTALL_BINDIR}
        )
    endif()

    # Install Python bindings
    if(PYTHON_BINDINGS_ENABLED)
        install(
            TARGETS _evo_audio
            LIBRARY DESTINATION ${AUDIO_INSTALL_PYTHONDIR}/evo_audio
        )

        install(
            FILES ${CMAKE_CURRENT_SOURCE_DIR}/python/evo_audio/__init__.py
            DESTINATION ${AUDIO_INSTALL_PYTHONDIR}/evo_audio
        )
    endif()
endif()

# -------------------------------------------------------
# Standalone: also output to source tree for development
# -------------------------------------------------------
if(AUDIO_STANDALONE AND PYTHON_BINDINGS_ENABLED)
    # Use CMAKE_LIBRARY_OUTPUT_DIRECTORY if set (e.g., by pip wheel build)
    # Otherwise output to source tree for local development
    if(NOT CMAKE_LIBRARY_OUTPUT_DIRECTORY)
        set_target_properties(_evo_audio PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/python/evo_audio
        )
    endif()
endif()

# -------------------------------------------------------
# Summary
# -------------------------------------------------------
message(STATUS "")
message(STATUS "[audio] Build Summary:")
message(STATUS "  Mode:           ${AUDIO_STANDALONE}")
message(STATUS "  audio_resampler: ON")
message(STATUS "  evo_audio:     ${PORTAUDIO_FOUND}")
message(STATUS "  Examples:        ${AUDIO_BUILD_EXAMPLES}")
message(STATUS "  Python:          ${PYTHON_BINDINGS_ENABLED}")
message(STATUS "")
