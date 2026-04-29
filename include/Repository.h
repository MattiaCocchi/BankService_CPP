#pragma once
#include <sqlite3.h>
#include <string>
#include <optional>
#include "Models.h"

class Repository {
public:
    explicit Repository(sqlite3* db) : db_(db) {}

    // Users
    bool                 insertUser(const std::string& username,
                                    const std::string& passwordHash);
    std::optional<User>  findUserByUsername(const std::string& username);

    // Accounts
    bool                    insertAccount(int userId, double initialBalance = 0.0);
    std::optional<Account>  findAccountByUserId(int userId);
    bool                    updateBalance(int accountId, double newBalance);

    // Transactions
    bool recordTransaction(int fromAccountId, int toAccountId, double amount);

private:
    sqlite3* db_;
};
