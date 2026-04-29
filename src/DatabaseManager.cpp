#include "DatabaseManager.h"
#include <fstream>
#include <sstream>
#include <iostream>

void DatabaseManager::initialize(const std::string& dbPath,
                                  const std::string& schemaPath) {
    if (initialized_) return;

    int rc = sqlite3_open(dbPath.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("Failed to open database: " + err);
    }

    loadSchema(schemaPath);
    initialized_ = true;
}

sqlite3* DatabaseManager::getConnection() const {
    if (!initialized_)
        throw std::runtime_error("Database not initialized");
    return db_;
}

void DatabaseManager::close() {
    if (db_) {
        sqlite3_close(db_);
        db_          = nullptr;
        initialized_ = false;
    }
}

DatabaseManager::~DatabaseManager() {
    close();
}

void DatabaseManager::execSQL(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::string err = errMsg ? errMsg : "Unknown error";
        sqlite3_free(errMsg);
        throw std::runtime_error("SQL error: " + err);
    }
}

void DatabaseManager::loadSchema(const std::string& schemaPath) {
    std::ifstream file(schemaPath);
    if (!file.is_open())
        throw std::runtime_error("Cannot open schema file: " + schemaPath);

    std::ostringstream ss;
    ss << file.rdbuf();
    execSQL(ss.str());
}
