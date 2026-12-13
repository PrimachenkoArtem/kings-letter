# Кроссплатформенная сборка курсовой (macOS clang + Windows MSVC/MinGW).
# Не требует Qt, windows.h и std::filesystem.
cmake_minimum_required(VERSION 3.10)
project(kings_letter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Исходники — каждый класс в своём файле.
set(GAME_SOURCES
    src/main.cpp
    src/Hero.cpp
    src/Villain.cpp
    src/World.cpp
    src/Scene.cpp
    src/Input.cpp
    src/MenuTree.cpp
    src/CastleExplore.cpp
    src/Game.cpp
)

add_executable(kings_letter ${GAME_SOURCES})

target_include_directories(kings_letter PRIVATE ${CMAKE_SOURCE_DIR}/src)

# Путь к данным игры зашивается на этапе CMake: бинарник находит файлы
# и при запуске из build/, и из корня репозитория.
file(TO_CMAKE_PATH "${CMAKE_SOURCE_DIR}/game_data" GAME_DATA_DIR)
target_compile_definitions(kings_letter PRIVATE GAME_DATA_DIR="${GAME_DATA_DIR}")

# Копия данных рядом с исполняемым файлом (удобно запускать из build/).
file(COPY ${CMAKE_SOURCE_DIR}/game_data DESTINATION ${CMAKE_BINARY_DIR})

if(MSVC)
    # UTF-8 в исходниках и консоли MSVC; без windows.h.
    target_compile_options(kings_letter PRIVATE /utf-8 /W4)
else()
    target_compile_options(kings_letter PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Qt-интерфейс собирается отдельной целью, чтобы консольная версия оставалась
# доступной на системах без установленного Qt.
find_package(Qt6 6.2 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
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
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(world_progression_test
        tests/WorldProgressionTest.cpp
        src/World.cpp
    )
    target_include_directories(world_progression_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_definitions(world_progression_test PRIVATE GAME_DATA_DIR="${GAME_DATA_DIR}")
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
