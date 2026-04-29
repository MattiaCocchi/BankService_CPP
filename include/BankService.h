#pragma once
#include "Repository.h"
#include <string>

struct ServiceResult {
    bool        success;
    std::string message;
    double      value = 0.0;

    static ServiceResult ok(const std::string& msg, double v = 0.0) {
        return {true, msg, v};
    }
    static ServiceResult fail(const std::string& msg) {
        return {false, msg, 0.0};
    }
};

class BankService {
public:
    explicit BankService(Repository& repo) : repo_(repo) {}

    ServiceResult registerUser(const std::string& username,
                               const std::string& password);
    ServiceResult login(const std::string& username,
                        const std::string& password);
    ServiceResult deposit(int userId, double amount);
    ServiceResult withdraw(int userId, double amount);
    ServiceResult transferByUsername(const std::string& fromUsername,
                                     const std::string& toUsername,
                                     double amount);
    ServiceResult getBalance(int userId);

private:
    Repository& repo_;

    sqlite3*    db() const;
    std::string hashPassword(const std::string& password) const;
    void        beginTransaction();
    void        commitTransaction();
    void        rollbackTransaction();
};
