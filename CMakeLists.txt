cmake_minimum_required(VERSION 3.16)
project(KruskalMST LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(kruskal_core STATIC
    src/DSU.cpp
    src/Graph.cpp
    src/MSTResult.cpp
    src/GraphIO.cpp
    src/Generator.cpp
)
target_include_directories(kruskal_core PUBLIC include)

add_executable(stage4_test tests/stage4_test.cpp)
target_link_libraries(stage4_test PRIVATE kruskal_core)
set_target_properties(stage4_test PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

add_executable(stage5_test tests/stage5_test.cpp)
target_link_libraries(stage5_test PRIVATE kruskal_core)
set_target_properties(stage5_test PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

add_executable(stage6_test tests/stage6_test.cpp)
target_link_libraries(stage6_test PRIVATE kruskal_core)
set_target_properties(stage6_test PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

# Основная программа (меню + CLI).
add_executable(main src/main.cpp src/Menu.cpp)
target_link_libraries(main PRIVATE kruskal_core)
set_target_properties(main PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME stage4 COMMAND stage4_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME stage5 COMMAND stage5_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME stage6 COMMAND stage6_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})