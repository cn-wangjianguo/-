cmake_minimum_required(VERSION 3.16)
project(SmartHomeMonitorServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
find_package(CURL REQUIRED)

execute_process(
    COMMAND mysql_config --cflags
    OUTPUT_VARIABLE MYSQLCLIENT_CFLAGS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND mysql_config --libs
    OUTPUT_VARIABLE MYSQLCLIENT_LIBS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if (NOT MYSQLCLIENT_LIBS)
    message(FATAL_ERROR "mysql_config not found or mysqlclient development files are missing")
endif()
separate_arguments(MYSQLCLIENT_CFLAGS)
separate_arguments(MYSQLCLIENT_LIBS)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(SmartHomeMonitorServer
    src/main.cpp
    src/Config.cpp
    src/Logger.cpp
    src/Protocol.cpp
    src/Utils.cpp
    src/Database.cpp
    src/Services.cpp
    src/HttpClient.cpp
    src/Server.cpp
)

target_link_libraries(SmartHomeMonitorServer
    Threads::Threads
    CURL::libcurl
    ${MYSQLCLIENT_LIBS}
    crypt
)

target_compile_options(SmartHomeMonitorServer PRIVATE -Wall -Wextra -Wpedantic)
target_compile_options(SmartHomeMonitorServer PRIVATE ${MYSQLCLIENT_CFLAGS})
