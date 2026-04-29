#include "Repository.h"
#include <stdexcept>

static sqlite3_stmt* prepare(sqlite3* db, const std::string& sql) {
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("Prepare failed: ") + sqlite3_errmsg(db));
    return stmt;
}

// ── Users ─────────────────────────────────────────────────────────────────────

bool Repository::insertUser(const std::string& username,
                             const std::string& passwordHash) {
    const char* sql = "INSERT INTO users (username, password_hash) VALUES (?, ?);";
    sqlite3_stmt* stmt = prepare(db_, sql);
    sqlite3_bind_text(stmt, 1, username.c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, passwordHash.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::optional<User> Repository::findUserByUsername(const std::string& username) {
    const char* sql =
        "SELECT id, username, password_hash FROM users WHERE username = ?;";
    sqlite3_stmt* stmt = prepare(db_, sql);
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    std::optional<User> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        User u;
        u.id           = sqlite3_column_int(stmt, 0);
        u.username     = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        u.passwordHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        result = u;
    }
    sqlite3_finalize(stmt);
    return result;
}

// ── Accounts ──────────────────────────────────────────────────────────────────

bool Repository::insertAccount(int userId, double initialBalance) {
    const char* sql =
        "INSERT INTO accounts (user_id, balance) VALUES (?, ?);";
    sqlite3_stmt* stmt = prepare(db_, sql);
    sqlite3_bind_int(stmt,    1, userId);
    sqlite3_bind_double(stmt, 2, initialBalance);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::optional<Account> Repository::findAccountByUserId(int userId) {
    const char* sql =
        "SELECT id, user_id, balance FROM accounts WHERE user_id = ?;";
    sqlite3_stmt* stmt = prepare(db_, sql);
    sqlite3_bind_int(stmt, 1, userId);

    std::optional<Account> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        Account a;
        a.id      = sqlite3_column_int(stmt,    0);
        a.userId  = sqlite3_column_int(stmt,    1);
        a.balance = sqlite3_column_double(stmt, 2);
        result = a;
    }
    sqlite3_finalize(stmt);
    return result;
}

bool Repository::updateBalance(int accountId, double newBalance) {
    const char* sql = "UPDATE accounts SET balance = ? WHERE id = ?;";
    sqlite3_stmt* stmt = prepare(db_, sql);
    sqlite3_bind_double(stmt, 1, newBalance);
    sqlite3_bind_int(stmt,    2, accountId);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

// ── Transactions ──────────────────────────────────────────────────────────────

bool Repository::recordTransaction(int fromAccountId, int toAccountId, double amount) {
    const char* sql =
        "INSERT INTO transactions (from_account, to_account, amount) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt = prepare(db_, sql);

    if (fromAccountId < 0) sqlite3_bind_null(stmt, 1);
    else                   sqlite3_bind_int(stmt,  1, fromAccountId);

    if (toAccountId < 0)   sqlite3_bind_null(stmt, 2);
    else                   sqlite3_bind_int(stmt,  2, toAccountId);

    sqlite3_bind_double(stmt, 3, amount);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}
