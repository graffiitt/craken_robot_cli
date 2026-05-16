cmake_minimum_required(VERSION 3.20)

project(ExecPlugin VERSION 0.1 LANGUAGES CXX)

# set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PostgreSQL_ROOT "/Users/vlad/programming/qt/craken_2/services/pgsql") # Укажите путь к корню PostgreSQL
set(PostgreSQL_INCLUDE_DIR "/Users/vlad/programming/qt/craken_2/services/pgsql/include") # Путь к заголовочным файлам
set(PostgreSQL_LIBRARY "/Users/vlad/programming/qt/craken_2/services/pgsql/lib/libpq.5.dylib") # Путь к libpq (для macOS)
find_package(PostgreSQL REQUIRED)
if (PostgreSQL_FOUND)
    message(STATUS "PostgreSQL найден: ${PostgreSQL_INCLUDE_DIRS}")
    message(STATUS "PostgreSQL библиотеки: ${PostgreSQL_LIBRARIES}")
else()
    message(FATAL_ERROR "PostgreSQL не найден")
endif()

set(LIB_TYPE "STATIC")

FILE(GLOB ORIGIN *.h *.cpp)
FILE(GLOB CMDS */*/*.h */*/*.cpp)

set(PROJECT_SOURCES
        ${ORIGIN}
        ${CMDS}
)

add_library(
        ${PROJECT_NAME} ${LIB_TYPE}
        ${PROJECT_SOURCES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        ${PostgreSQL_LIBRARIES}
        IOPlugin
        RobotPlugin
)

target_include_directories(${PROJECT_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${PostgreSQL_INCLUDE_DIRS}
)
