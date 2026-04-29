cmake_minimum_required(VERSION 3.16)
project(BankingSystem LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Definiamo i sorgenti della libreria core (senza GLOB per evitare errori)
set(CORE_SOURCES 
    "src/DatabaseManager.cpp"
    "src/Repository.cpp"
    "src/BankService.cpp"
    "src/sqlite3.c"
)

# 2. Creiamo la libreria
add_library(banking_core STATIC ${CORE_SOURCES})

# 3. Specifichiamo dove sono gli header (.h)
# PUBLIC significa che chiunque usi banking_core vedrà anche questi include
target_include_directories(banking_core PUBLIC "${CMAKE_SOURCE_DIR}/include")

# 4. Opzioni di compilazione
if(MSVC)
    target_compile_options(banking_core PRIVATE /W4)
    target_compile_definitions(banking_core PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(banking_core PRIVATE -Wall -Wextra)
endif()

# ── Eseguibile principale ─────────────────────────────────────────────────────
add_executable(banking src/main.cpp)
target_link_libraries(banking PRIVATE banking_core)

# ── Test ──────────────────────────────────────────────────────────────────────
# Assicurati che il percorso tests/test_bank.cpp sia corretto rispetto a questo file
if(EXISTS "${CMAKE_SOURCE_DIR}/tests/test_bank.cpp")
    add_executable(test_bank tests/test_bank.cpp)
    target_link_libraries(test_bank PRIVATE banking_core)
    
    # Questo comando copia la cartella 'db' nella cartella dell'eseguibile ogni volta che compili
    add_custom_command(TARGET test_bank POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/db" "$<TARGET_FILE_DIR:test_bank>/db")
endif()

enable_testing()
add_test(NAME BankTests COMMAND test_bank WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")