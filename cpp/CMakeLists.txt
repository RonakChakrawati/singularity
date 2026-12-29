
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
add_executable(engine
    src/engine_main.cpp
    src/tcp_server.cpp
    src/protocol.cpp
    src/simple_json.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)
add_executable(matching_engine_tests
    tests/matching_engine_tests.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)
add_executable(protocol_tests
    tests/protocol_tests.cpp
    src/protocol.cpp
    src/simple_json.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)

target_include_directories(exchange PRIVATE
    include
)
target_include_directories(engine PRIVATE
    include src
)
target_include_directories(matching_engine_tests PRIVATE
    include
)
target_include_directories(protocol_tests PRIVATE
    include
)

enable_testing()
add_test(NAME exchange_orderbook_self_check COMMAND exchange)
add_test(NAME matching_engine_self_check COMMAND matching_engine_tests)
add_test(NAME protocol_self_check COMMAND protocol_tests)
find_program(SINGULARITY_PYTHON3 NAMES python3)
if(SINGULARITY_PYTHON3)
    add_test(NAME tcp_integration_self_check
        COMMAND ${SINGULARITY_PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/tests/tcp_integration.py
                $<TARGET_FILE:engine>)
endif()
