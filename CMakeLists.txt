cmake_minimum_required(VERSION 3.16)

project(cc3067_lab2_sender VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(sender_core
    src/presentation/Presentation.cpp
    src/link/Hamming.cpp
    src/link/Fletcher.cpp
    src/link/Factory.cpp
    src/noise/Noise.cpp
    src/protocol/Protocol.cpp
    src/transmission/TcpClient.cpp
)
target_include_directories(sender_core PUBLIC src)

if(MSVC)
    target_compile_options(sender_core PRIVATE /W4)
else()
    target_compile_options(sender_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(sender_core PUBLIC ws2_32)
endif()

add_executable(emisor
    src/main.cpp
    src/application/Application.cpp
)
target_link_libraries(emisor PRIVATE sender_core)

if(MSVC)
    target_compile_options(emisor PRIVATE /W4)
else()
    target_compile_options(emisor PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(sender_tests tests/tests.cpp)
target_link_libraries(sender_tests PRIVATE sender_core)
add_test(NAME sender_tests COMMAND sender_tests)

if(MSVC)
    target_compile_options(sender_tests PRIVATE /W4)
else()
    target_compile_options(sender_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(
        NAME receiver_tests
        COMMAND ${Python3_EXECUTABLE} -m unittest discover -s ${CMAKE_SOURCE_DIR}/receiver/tests -v
    )
    add_test(
        NAME e2e_tests
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_e2e.py
    )
    set_tests_properties(e2e_tests PROPERTIES
        ENVIRONMENT "EMISOR_PATH=$<TARGET_FILE:emisor>"
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
endif()
