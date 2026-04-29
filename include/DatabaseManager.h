#pragma once
#include <sqlite3.h>
#include <string>
#include <stdexcept>

class DatabaseManager {
public:
    static DatabaseManager& getInstance() {
        static DatabaseManager instance;
        return instance;
    }

    void initialize(const std::string& dbPath,
                    const std::string& schemaPath = "db/schema.sql");
    sqlite3* getConnection() const;
    void close();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

private:
    DatabaseManager() = default;
    ~DatabaseManager();

    sqlite3* db_       = nullptr;
    bool initialized_  = false;

    void loadSchema(const std::string& schemaPath);
    void execSQL(const std::string& sql);
};
