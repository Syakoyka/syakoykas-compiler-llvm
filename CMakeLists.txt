cmake_minimum_required(VERSION 3.16)
project(dsl_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include .)

# Собираем только файлы фронтенда (без codegen.cpp)
add_executable(dsl_compiler 
    src/ast.cpp
    src/lexer.cpp
    src/parser.cpp
    src/main.cpp
)