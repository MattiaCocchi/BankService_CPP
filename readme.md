BankService C++
A robust, lightweight banking system implementation in C++17. This project manages user accounts, secure authentication, and financial transactions using a persistent SQLite3 database.

Architecture and Design
The application follows a modular design to separate business logic from data access:

BankService: Handles the core business logic (deposits, withdrawals, and transfers).

Repository: Manages data access patterns and abstracts SQL operations.

DatabaseManager: A Singleton class responsible for database connection lifecycle and schema initialization.

SQLite3 Amalgamation: The database engine is integrated directly into the source tree for maximum portability and to avoid external dependency conflicts.

Key Features
User Persistence: All data is stored in a local .db file via SQLite.

Atomic Transactions: Ensures integrity during fund transfers between accounts.

Validation: Built-in logic to prevent negative deposits, overdrafts, and unauthorized access.

Automated Testing: A dedicated test suite to verify the consistency of the banking logic.

Prerequisites
CMake (version 3.16 or higher)

C++17 Compiler (MSVC for Windows, or GCC/Clang)

Build Instructions
To build the project from the root directory, execute the following commands:

Bash
# Generate the build system
cmake -B build

# Compile the project
cmake --build build
The executables (banking and test_bank) will be generated in the build/Debug/ (on Windows) or build/ (on Linux/macOS) directory.

Project Structure
Plaintext
├── db/               # SQL schema files
├── include/          # Header files (.h)
├── src/              # Source files (.cpp) and sqlite3.c
├── tests/            # Unit test implementation
└── CMakeLists.txt    # Build configuration
Usage
Ensure the db/schema.sql file is in the expected directory relative to the executable.

Execute banking to start the main application interface.