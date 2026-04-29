cmake_minimum_required(VERSION 3.16)
project(BankingSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── SQLite3 ───────────────────────────────────────────────────────────────────
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

# ── Include path condiviso ────────────────────────────────────────────────────
include_directories(${CMAKE_SOURCE_DIR}/include)

# ── Logica per le opzioni di compilazione (MSVC vs GCC/Clang) ─────────────────
if(MSVC)
    set(MY_COMPILE_OPTIONS /W4)
else()
    set(MY_COMPILE_OPTIONS -Wall -Wextra -Wpedantic)
endif()

# ── Libreria core ─────────────────────────────────────────────────────────────
file(GLOB CORE_SOURCES "src/DatabaseManager.cpp"
                        "src/Repository.cpp"
                        "src/BankService.cpp")

add_library(banking_core STATIC ${CORE_SOURCES})
target_include_directories(banking_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${SQLITE3_INCLUDE_DIRS})
target_link_libraries(banking_core PUBLIC ${SQLITE3_LIBRARIES})
target_compile_options(banking_core PRIVATE ${MY_COMPILE_OPTIONS})

# ── Eseguibile principale ─────────────────────────────────────────────────────
add_executable(banking src/main.cpp)
target_link_libraries(banking PRIVATE banking_core)
target_compile_options(banking PRIVATE ${MY_COMPILE_OPTIONS}
    $<$<CONFIG:Release>:-O2>)

# ── Test ──────────────────────────────────────────────────────────────────────
add_executable(test_bank tests/test_bank.cpp)
target_link_libraries(test_bank PRIVATE banking_core)
target_compile_options(test_bank PRIVATE ${MY_COMPILE_OPTIONS})

enable_testing()
add_test(NAME BankTests
         COMMAND test_bank
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})