cmake_minimum_required(VERSION 4.0.2)
project(craken_cli)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

add_subdirectory(grpc_service)
add_subdirectory(ioplugin)
add_subdirectory(executor)
add_subdirectory(robot)
add_subdirectory(tests)

FILE(GLOB ORIGIN *.h *.cpp *.ui)

add_executable(${PROJECT_NAME}
    ${ORIGIN}
)

target_link_libraries(
    ${PROJECT_NAME}
    
    Qt${QT_VERSION_MAJOR}::Core
    grpc_service   
    IOPlugin
    ExecPlugin
    RobotPlugin
)
