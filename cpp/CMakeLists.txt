
cmake_minimum_required(VERSION 3.16)

project(SingularityExchange LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(exchange
    src/main.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)

target_include_directories(exchange PRIVATE
    include
)
