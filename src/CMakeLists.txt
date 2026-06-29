cmake_minimum_required(VERSION 3.20)
project(RelayKit VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Dependencies (system packages) ────────────────
# Requires: apt install libasio-dev libsqlite3-dev

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(ASIO IMPORTED_TARGET libasio)
    pkg_check_modules(SQLITE3 IMPORTED_TARGET sqlite3)
endif()

if(NOT ASIO_FOUND)
    # asio is header-only, just need the include dir
    find_path(ASIO_INCLUDE_DIR asio.hpp)
    if(NOT ASIO_INCLUDE_DIR)
        message(FATAL_ERROR "asio not found! Install: apt install libasio-dev")
    endif()
    message(STATUS "asio found: ${ASIO_INCLUDE_DIR}")
endif()

if(NOT SQLITE3_FOUND)
    find_package(SQLite3 REQUIRED)
endif()

# ── Library: relaykit ─────────────────────────────

set(RELAYKIT_SOURCES
    src/RelayEngine.cpp
    src/channels/TcpServerChannel.cpp
    src/channels/TcpClientChannel.cpp
    src/stores/InMemoryStore.cpp
    src/stores/SqliteStore.cpp
    src/stores/CsvStore.cpp
)

add_library(relaykit STATIC ${RELAYKIT_SOURCES})

target_include_directories(relaykit
    PUBLIC  include
    PRIVATE ${ASIO_INCLUDE_DIR}
            ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(relaykit
    PUBLIC  ${SQLite3_LIBRARIES}
)

if(MSVC)
    target_compile_options(relaykit PRIVATE /W4)
else()
    target_compile_options(relaykit PRIVATE -Wall -Wextra)
endif()

# ── Example: simple_relay ─────────────────────────

add_executable(simple_relay examples/simple_relay.cpp)
target_link_libraries(simple_relay relaykit)
target_include_directories(simple_relay PRIVATE include src/stores)
