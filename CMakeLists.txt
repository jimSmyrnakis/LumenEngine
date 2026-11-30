cmake_minimum_required(VERSION 3.24)
project(Lumen VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
option(LUMEN_WARNINGS_AS_ERRORS "Treat Lumen warnings as errors" ON)
option(LUMEN_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
include(CMake/Dependencies.cmake)

function(lumen_target target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc /utf-8)
    if(LUMEN_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(LUMEN_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
  if(LUMEN_SANITIZERS)
    if(WIN32 OR MSVC)
      message(FATAL_ERROR "LUMEN_SANITIZERS requires GCC/Clang on Linux or macOS")
    endif()
    target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
  endif()
endfunction()

add_library(Lumen STATIC
  Engine/Source/Platform.cpp
  Engine/Source/Scene.cpp
  Engine/Source/Serialization.cpp
  Engine/Source/Project.cpp
  Engine/Source/ScriptRuntime.cpp)
add_library(Lumen::Engine ALIAS Lumen)
target_include_directories(Lumen PUBLIC Engine/Include)
target_link_libraries(Lumen PUBLIC glm::glm nlohmann_json::nlohmann_json PRIVATE LumenLua)
target_compile_definitions(Lumen PUBLIC GLM_FORCE_RADIANS GLM_FORCE_DEPTH_ZERO_TO_ONE)
lumen_target(Lumen)

add_library(LumenEditorCore STATIC Editor/Source/CommandProcessor.cpp)
target_include_directories(LumenEditorCore PUBLIC Editor/Include)
target_link_libraries(LumenEditorCore PUBLIC Lumen)
lumen_target(LumenEditorCore)
add_executable(LumenEditor Editor/Source/Main.cpp)
target_link_libraries(LumenEditor PRIVATE LumenEditorCore)
lumen_target(LumenEditor)
add_executable(LumenRuntime Runtime/Source/Main.cpp)
target_link_libraries(LumenRuntime PRIVATE Lumen)
lumen_target(LumenRuntime)
if(MINGW)
  target_link_options(LumenRuntime PRIVATE -static -municode)
  target_link_options(LumenEditor PRIVATE -static -municode)
endif()
configure_file(ThirdPartyNotices.txt "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/ThirdPartyNotices.txt" COPYONLY)
add_custom_command(TARGET LumenRuntime POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/ThirdPartyNotices.txt" "$<TARGET_FILE_DIR:LumenRuntime>/ThirdPartyNotices.txt")

if(BUILD_TESTING)
  add_executable(LumenTests Tests/Tests.cpp)
  target_link_libraries(LumenTests PRIVATE LumenEditorCore)
  target_compile_definitions(LumenTests PRIVATE LUMEN_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  lumen_target(LumenTests)
  add_test(NAME Lumen.Unit COMMAND LumenTests)
  add_test(NAME Lumen.FeatureLab COMMAND LumenRuntime
    --project "${CMAKE_CURRENT_SOURCE_DIR}/Assets/FeatureLab" --scene Scene.json --frames 120 --dt 0.016666666666666666)
  set_tests_properties(Lumen.Unit Lumen.FeatureLab PROPERTIES TIMEOUT 30)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME Lumen.ProtocolAndExport COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Integration.py"
    "$<TARGET_FILE:LumenEditor>" "$<TARGET_FILE:LumenRuntime>"
    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/FeatureLab" "${CMAKE_CURRENT_BINARY_DIR}/Integration")
  set_tests_properties(Lumen.ProtocolAndExport PROPERTIES TIMEOUT 60)
endif()

install(TARGETS LumenRuntime RUNTIME DESTINATION bin)
install(FILES ThirdPartyNotices.txt DESTINATION bin)
