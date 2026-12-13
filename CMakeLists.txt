cmake_minimum_required(VERSION 3.16)
project(mini_flatbuf LANGUAGES CXX)

add_library(mini_flatbuf INTERFACE)
target_include_directories(mini_flatbuf INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(mini_flatbuf INTERFACE cxx_std_17)

add_executable(mini_flatc src\\mini_flatc.cpp)
target_link_libraries(mini_flatc PRIVATE mini_flatbuf)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_wire tests/test_wire.cpp)
  target_link_libraries(test_wire PRIVATE mini_flatbuf)
  add_test(NAME wire COMMAND test_wire)
  add_executable(test_builder tests/test_builder.cpp)
  target_link_libraries(test_builder PRIVATE mini_flatbuf)
  add_test(NAME builder COMMAND test_builder)
  add_executable(test_reader tests/test_reader.cpp)
  target_link_libraries(test_reader PRIVATE mini_flatbuf)
  add_test(NAME reader COMMAND test_reader)
  add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/example_generated.h"
    COMMAND mini_flatc "${CMAKE_CURRENT_SOURCE_DIR}/tests/example.fbs"
                       "${CMAKE_CURRENT_BINARY_DIR}/example_generated.h"
    DEPENDS mini_flatc "${CMAKE_CURRENT_SOURCE_DIR}/tests/example.fbs"
    VERBATIM)
  add_executable(test_generated tests/test_generated.cpp "${CMAKE_CURRENT_BINARY_DIR}/example_generated.h")
  target_include_directories(test_generated PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(test_generated PRIVATE mini_flatbuf)
  add_test(NAME generated COMMAND test_generated)
  add_test(NAME invalid_schema COMMAND mini_flatc
           "${CMAKE_CURRENT_SOURCE_DIR}/tests/invalid.fbs"
           "${CMAKE_CURRENT_BINARY_DIR}/invalid_generated.h")
  set_tests_properties(invalid_schema PROPERTIES WILL_FAIL TRUE)
  add_test(NAME conflicting_schema COMMAND mini_flatc
           "${CMAKE_CURRENT_SOURCE_DIR}/tests/conflicting.fbs"
           "${CMAKE_CURRENT_BINARY_DIR}/conflicting_generated.h")
  set_tests_properties(conflicting_schema PROPERTIES WILL_FAIL TRUE)

  set(MINI_FLATBUF_REFERENCE_FLATC "" CACHE FILEPATH "Official flatc executable for interoperability tests")
  set(MINI_FLATBUF_REFERENCE_INCLUDE "" CACHE PATH "Official FlatBuffers include directory")
  if(MINI_FLATBUF_REFERENCE_FLATC OR MINI_FLATBUF_REFERENCE_INCLUDE)
    if(NOT MINI_FLATBUF_REFERENCE_FLATC OR NOT MINI_FLATBUF_REFERENCE_INCLUDE)
      message(FATAL_ERROR "Both official flatc and include directory are required")
    endif()
    add_custom_command(
      OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/reference/example_generated.h"
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/reference"
      COMMAND "${MINI_FLATBUF_REFERENCE_FLATC}" --cpp -o "${CMAKE_CURRENT_BINARY_DIR}/reference"
              "${CMAKE_CURRENT_SOURCE_DIR}/tests/example.fbs"
      DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/example.fbs" "${MINI_FLATBUF_REFERENCE_FLATC}"
      VERBATIM)
    add_executable(test_interop tests/test_interop.cpp
                   "${CMAKE_CURRENT_BINARY_DIR}/reference/example_generated.h")
    target_include_directories(test_interop PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/reference"
                               "${MINI_FLATBUF_REFERENCE_INCLUDE}")
    target_link_libraries(test_interop PRIVATE mini_flatbuf)
    add_test(NAME interop COMMAND test_interop)
  endif()

  set(test_targets test_wire test_builder test_reader test_generated)
  if(TARGET test_interop)
    list(APPEND test_targets test_interop)
  endif()
  foreach(test_target IN LISTS test_targets)
    if(MSVC)
      target_compile_options(${test_target} PRIVATE /UNDEBUG)
    else()
      target_compile_options(${test_target} PRIVATE -UNDEBUG)
    endif()
  endforeach()
endif()
