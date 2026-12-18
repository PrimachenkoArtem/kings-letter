# Qt-приложение «Письмо короля».
cmake_minimum_required(VERSION 3.10)
project(kings_letter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ресурсы доступны рядом с бинарником и из исходного каталога.
file(TO_CMAKE_PATH "${CMAKE_SOURCE_DIR}/game_data" GAME_DATA_DIR)
file(COPY ${CMAKE_SOURCE_DIR}/game_data DESTINATION ${CMAKE_BINARY_DIR})

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

add_executable(kings_letter_gui
    src/gui/main.cpp
    src/gui/MainWindow.cpp
    src/Hero.cpp
    src/Villain.cpp
    src/World.cpp
    src/Scene.cpp
)
target_include_directories(kings_letter_gui PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(kings_letter_gui PRIVATE GAME_DATA_DIR="${GAME_DATA_DIR}")
target_link_libraries(kings_letter_gui PRIVATE Qt6::Widgets)

if(MSVC)
    target_compile_options(kings_letter_gui PRIVATE /utf-8 /W4)
else()
    target_compile_options(kings_letter_gui PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    set(WORLD_PROGRESSION_TEST_DATA_DIR "${CMAKE_CURRENT_BINARY_DIR}/world_progression_test_data")
    file(MAKE_DIRECTORY "${WORLD_PROGRESSION_TEST_DATA_DIR}/saves")

    add_executable(world_progression_test
        tests/WorldProgressionTest.cpp
        src/World.cpp
    )
    target_include_directories(world_progression_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_definitions(world_progression_test PRIVATE
        GAME_DATA_DIR="${WORLD_PROGRESSION_TEST_DATA_DIR}"
    )
    add_test(NAME world_progression COMMAND world_progression_test)

    add_executable(scene_location_test
        tests/SceneLocationTest.cpp
        src/Scene.cpp
    )
    target_include_directories(scene_location_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_definitions(scene_location_test PRIVATE GAME_DATA_DIR="${GAME_DATA_DIR}")
    add_test(NAME scene_locations COMMAND scene_location_test)

    add_executable(role_mechanics_test
        tests/RoleMechanicsTest.cpp
        src/Hero.cpp
        src/Villain.cpp
        src/World.cpp
    )
    target_include_directories(role_mechanics_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_definitions(role_mechanics_test PRIVATE GAME_DATA_DIR="${GAME_DATA_DIR}")
    add_test(NAME role_mechanics COMMAND role_mechanics_test)
endif()
