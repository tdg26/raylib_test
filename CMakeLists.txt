cmake_minimum_required(VERSION 3.24)
project(raylib_test LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)

add_executable(raylib_test "raylib_test/core/core.cpp" "raylib_test/core/core.h" "raylib_test/main.cpp"  )

add_custom_target(copy_resources
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:raylib_test>/resources"
    COMMENT "Copying resources"
)

add_dependencies(raylib_test copy_resources)
target_include_directories(raylib_test PRIVATE ${CMAKE_SOURCE_DIR}/raylib/include)
target_link_libraries(raylib_test PRIVATE
    ${CMAKE_SOURCE_DIR}/raylib_test/core/lib/raylib.lib
    winmm
)