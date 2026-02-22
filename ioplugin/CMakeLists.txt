cmake_minimum_required(VERSION 3.20)

project(IOPlugin VERSION 0.1 LANGUAGES CXX)

# set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS SerialBus)


set(LIB_TYPE "STATIC")

FILE(GLOB ORIGIN *.h *.cpp *.ui)

set(PROJECT_SOURCES
        ${ORIGIN}
)

add_library(
        ${PROJECT_NAME} ${LIB_TYPE}
        ${PROJECT_SOURCES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::SerialBus
)

target_include_directories(${PROJECT_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)
