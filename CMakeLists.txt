cmake_minimum_required(VERSION 3.16)
project(RAVE93Native VERSION 0.5.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(RAVE93_BUILD_VST3 "Build the VST3 plugin using DISTRHO Plugin Framework" ON)
add_executable(rave93-engine-test src/engine.cpp tests/engine_test.cpp)
# Keep assertions active in optimized builds: these are the offline-render gates.
if(MSVC)
  target_compile_options(rave93-engine-test PRIVATE /UNDEBUG)
else()
  target_compile_options(rave93-engine-test PRIVATE -UNDEBUG)
endif()
add_executable(rave93-voice-display-test src/engine.cpp tests/voice_display_test.cpp)
if(MSVC)
  target_compile_options(rave93-voice-display-test PRIVATE /UNDEBUG)
else()
  target_compile_options(rave93-voice-display-test PRIVATE -UNDEBUG)
endif()
add_executable(rave93-layer-test src/engine.cpp src/layers.cpp src/mutator/engine.cpp src/piano/engine.cpp src/piano/bank.cpp tests/layer_test.cpp)
add_executable(rave93-mutator-test src/mutator/engine.cpp tests/mutator_test.cpp)
add_executable(rave93-piano-test src/piano/engine.cpp src/piano/bank.cpp src/engine.cpp src/layers.cpp src/mutator/engine.cpp tests/piano_test.cpp)
if(MSVC)
  target_compile_options(rave93-layer-test PRIVATE /UNDEBUG)
  target_compile_options(rave93-mutator-test PRIVATE /UNDEBUG)
  target_compile_options(rave93-piano-test PRIVATE /UNDEBUG)
else()
  target_compile_options(rave93-layer-test PRIVATE -UNDEBUG)
  target_compile_options(rave93-mutator-test PRIVATE -UNDEBUG)
  target_compile_options(rave93-piano-test PRIVATE -UNDEBUG)
endif()
enable_testing()
add_test(NAME native-engine COMMAND rave93-engine-test)
add_test(NAME voice-display COMMAND rave93-voice-display-test)
add_test(NAME layered-engine COMMAND rave93-layer-test)
add_test(NAME mutator-engine COMMAND rave93-mutator-test)
add_test(NAME piano-engine COMMAND rave93-piano-test "${CMAKE_CURRENT_SOURCE_DIR}/resources")
if(RAVE93_BUILD_VST3)
  if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/DPF/CMakeLists.txt")
    message(FATAL_ERROR "Clone DPF recursively into ./DPF (see README.md).")
  endif()
  add_subdirectory(DPF EXCLUDE_FROM_ALL)
  dpf_add_plugin(RAVE93Native
    TARGETS vst3
    UI_TYPE opengl
    FILES_UI src/ui.cpp
    FILES_DSP src/plugin.cpp src/engine.cpp src/layers.cpp src/mutator/engine.cpp src/piano/engine.cpp src/piano/bank.cpp)
  target_include_directories(RAVE93Native PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
  set(PIANO_RESOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/RAVE93_Piano_v8.pcm"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/RAVE93_Piano_v13.pcm"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/RAVE93_Piano_v16.pcm"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/PIANO_SAMPLE_ATTRIBUTION.txt"
    "${CMAKE_CURRENT_SOURCE_DIR}/LICENSES/Salamander-CC-BY-3.0.txt")
  set(PIANO_BUNDLE_DIR "${CMAKE_BINARY_DIR}/bin/RAVE93Native.vst3/Contents/Resources")
  set_property(TARGET RAVE93Native-vst3 APPEND PROPERTY LINK_DEPENDS "${PIANO_RESOURCES}")
  add_custom_command(TARGET RAVE93Native-vst3 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PIANO_BUNDLE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PIANO_RESOURCES} "${PIANO_BUNDLE_DIR}"
    VERBATIM)
  if(MINGW)
    # Avoid requiring a separate MinGW runtime on a musician's computer.
    target_link_options(RAVE93Native-vst3 PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
endif()
