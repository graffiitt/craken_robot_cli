cmake_minimum_required(VERSION 3.20)

project(PlannerTests LANGUAGES CXX)

file(GLOB TEST_SRC *.cpp)

add_executable(planner_tests ${TEST_SRC})

target_include_directories(planner_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/robot
)

target_link_libraries(planner_tests PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    RobotPlugin
)
