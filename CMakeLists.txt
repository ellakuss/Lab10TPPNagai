cmake_minimum_required(VERSION 3.25)
project(Lab10Variant12 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SqliteOrm CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

# Ядро: ORM + Repository (з лаби 8) + патерни State / Strategy / Observer / Facade
add_library(surveillance_core STATIC
    src/database.cpp
    src/camera_repository.cpp
    src/event_repository.cpp
    src/event_history_repository.cpp
    src/camera_journal_repository.cpp
    src/time_utils.cpp
    src/event_state.cpp
    src/priority_strategy.cpp
    src/event_observer.cpp
    src/observers.cpp
    src/surveillance_facade.cpp
)
target_include_directories(surveillance_core PUBLIC include)
target_link_libraries(surveillance_core PUBLIC
    sqlite_orm::sqlite_orm
    unofficial::sqlite3::sqlite3
)

# Застосунок
add_executable(Lab10Variant12 src/main.cpp src/demo.cpp)
target_link_libraries(Lab10Variant12 PRIVATE surveillance_core)

# Модульні тести (GoogleTest)
enable_testing()
add_executable(Lab10Tests
    tests/test_main.cpp
    tests/test_time_utils.cpp
    tests/test_state.cpp
    tests/test_strategy.cpp
    tests/test_observer.cpp
    tests/test_facade.cpp
)
target_link_libraries(Lab10Tests PRIVATE surveillance_core GTest::gtest)
add_test(NAME Lab10Tests COMMAND Lab10Tests)

if(MSVC)
  target_compile_options(surveillance_core PRIVATE /W4 /permissive- /utf-8)
  target_compile_options(Lab10Variant12 PRIVATE /W4 /permissive- /utf-8)
  target_compile_options(Lab10Tests PRIVATE /W4 /permissive- /utf-8)
endif()
