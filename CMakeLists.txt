cmake_minimum_required(VERSION 3.16)
project(BankingSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Sources ───────────────────────────────────────────────────────────────────
add_executable(banking
    main.cpp
    DatabaseManager.cpp
    Repository.cpp
    BankService.cpp
)

# ── SQLite3 ───────────────────────────────────────────────────────────────────
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

target_include_directories(banking PRIVATE ${SQLITE3_INCLUDE_DIRS})
target_link_libraries(banking PRIVATE ${SQLITE3_LIBRARIES})

# ── Compiler warnings ─────────────────────────────────────────────────────────
target_compile_options(banking PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)
