cmake_minimum_required(VERSION 3.10)
project(responsive-ui-demo)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add minifb as a subdirectory (it has its own CMakeLists.txt)
add_subdirectory(minifb)

# Frozen demo (single-threaded - freezes)
add_executable(frozen frozen.cpp)
target_link_libraries(frozen minifb)
target_include_directories(frozen PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Responsive demo (multi-threaded - stays responsive)
add_executable(responsive responsive.cpp)
target_link_libraries(responsive minifb)
target_include_directories(responsive PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Threading support
find_package(Threads REQUIRED)
target_link_libraries(responsive Threads::Threads)
