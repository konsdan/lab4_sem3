cmake_minimum_required(VERSION 3.20)
project(mt_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_library(util src/util/stopwatch.cpp)
target_include_directories(util PUBLIC include)

add_library(sync_primitives
    src/sync/spin_lock.cpp
    src/sync/semaphore.cpp
    src/sync/barrier.cpp
    src/sync/monitor.cpp
    src/sync/spin_wait.cpp
)
target_include_directories(sync_primitives PUBLIC include)
target_link_libraries(sync_primitives PUBLIC Threads::Threads)

add_library(tasks
    src/tasks/race_task.cpp
    src/tasks/geo_task.cpp
    src/tasks/readers_writers.cpp
    src/tasks/rw_log.cpp
)
target_include_directories(tasks PUBLIC include)
target_link_libraries(tasks PUBLIC sync_primitives util)

add_library(cli src/cli/options.cpp)
target_include_directories(cli PUBLIC include)

add_executable(lab src/main.cpp)
target_link_libraries(lab PRIVATE cli tasks util)