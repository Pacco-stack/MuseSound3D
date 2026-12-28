# MuseSound3DBox — CMake (Windows x64, VS2022 + VISE SDK only)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Build on Windows (see README-BUILD.md):
#   cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=C:\SDK\VISE-Offline-Luau-0.1.0-windows-x64
#   cmake --build build --config Release
# This file deliberately refuses to configure on non-Windows hosts: the
# plugin needs the Windows SDK (WASAPI / WinMM) and the VISE SDK, neither
# of which exists on the Linux research VM. Do NOT try to cross-compile it
# there; see BUILD-STATUS.md.
cmake_minimum_required(VERSION 3.24)
project(MuseSound3DBox VERSION 0.3.14 LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "MuseSound3DBox builds on Windows x64 only (VS2022 + Windows SDK + VISE SDK). See README-BUILD.md.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "MuseSound3DBox requires a 64-bit (x64) build.")
endif()

find_package(VISE CONFIG REQUIRED)

add_library(MuseSound3DBox MODULE
  src/plugin.cpp
  src/ring.cpp
  src/log.cpp
  src/config.cpp
  src/capture.cpp
  src/dsp.cpp
  src/beat.cpp
  src/output.cpp
  src/mp3/decoder.cpp
  src/mp3/library.cpp
  src/mp3/player.cpp
)

target_link_libraries(MuseSound3DBox PRIVATE
  vise::sdk_cpp
  winmm        # waveOut* (output.cpp)
  ole32        # COM / WASAPI activation (capture.cpp)
  uuid         # __uuidof / GUIDs used by WASAPI
  shell32      # ShellExecuteW for the v0.2 Spotify auto-start (capture.cpp)
  mmdevapi     # ActivateAudioInterfaceAsync (capture.cpp) — lives in
               # Mmdevapi.dll; sem ela o link falha com
               # "unresolved external symbol __imp_ActivateAudioInterfaceAsync".
               # Adicionado na preparação do build no GitHub Actions (2026-12-27);
               # o CMakeLists original em ../build/ não tinha essa lib.
)

target_compile_features(MuseSound3DBox PRIVATE cxx_std_20)
target_compile_definitions(MuseSound3DBox PRIVATE
  NOMINMAX WIN32_LEAN_AND_MEAN _UNICODE UNICODE
)
if(MSVC)
  target_compile_options(MuseSound3DBox PRIVATE /W4 /EHsc /permissive-)
endif()

set_target_properties(MuseSound3DBox PROPERTIES
  PREFIX ""
  SUFFIX ".asi"
  OUTPUT_NAME "MuseSound3DBox"
)

# Copy the sample .ini next to the built .asi so the test package is complete.
add_custom_command(TARGET MuseSound3DBox POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_CURRENT_SOURCE_DIR}/MuseSound3DBox.ini
          $<TARGET_FILE_DIR:MuseSound3DBox>/MuseSound3DBox.ini
  COMMENT "Copying MuseSound3DBox.ini next to the .asi"
)
