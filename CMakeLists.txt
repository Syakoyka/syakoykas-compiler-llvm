cmake_minimum_required(VERSION 3.16)
project(dsl_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

include_directories(${LLVM_INCLUDE_DIRS} include .)
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
add_compile_definitions(${LLVM_DEFINITIONS_LIST})

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(dsl_compiler ${SOURCES})

llvm_map_components_to_libnames(llvm_libs core support nativecodegen)
target_link_libraries(dsl_compiler PRIVATE ${llvm_libs})