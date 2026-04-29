#pragma once
#include <string>

struct User {
    int         id;
    std::string username;
    std::string passwordHash;
};

struct Account {
    int    id;
    int    userId;
    double balance;
};
