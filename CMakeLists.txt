cmake_minimum_required(VERSION 3.16)
project(mini_flatbuf LANGUAGES CXX)

add_library(mini_flatbuf INTERFACE)
target_include_directories(mini_flatbuf INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(mini_flatbuf INTERFACE cxx_std_17)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_wire tests/test_wire.cpp)
  target_link_libraries(test_wire PRIVATE mini_flatbuf)
  add_test(NAME wire COMMAND test_wire)
endif()
