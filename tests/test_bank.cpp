#include <iostream>
#include <cassert>
#include <cstdio>
#include "DatabaseManager.h"
#include "Repository.h"
#include "BankService.h"

#define CHECK(cond, msg) \
    if (!(cond)) { std::cerr << "FAIL: " << msg << "\n"; return 1; } \
    else          { std::cout << "  PASS: " << msg << "\n"; }

int main() {
    const char* testDb     = "test_bank.db";
    const char* schemaPath = "db/schema.sql";

    remove(testDb);
    DatabaseManager::getInstance().initialize(testDb, schemaPath);
    Repository  repo(DatabaseManager::getInstance().getConnection());
    BankService svc(repo);

    std::cout << "\n=== Register ===\n";
    auto r1 = svc.registerUser("alice", "pass1");
    CHECK(r1.success, "Register alice");

    auto r2 = svc.registerUser("alice", "pass1");
    CHECK(!r2.success, "Duplicate alice rejected");

    auto r3 = svc.registerUser("bob", "pass2");
    CHECK(r3.success, "Register bob");

    std::cout << "\n=== Login ===\n";
    auto l1 = svc.login("alice", "pass1");
    CHECK(l1.success, "Login alice OK");
    int aliceId = (int)l1.value;

    auto l2 = svc.login("alice", "wrongpass");
    CHECK(!l2.success, "Wrong password rejected");

    auto l3 = svc.login("bob", "pass2");
    CHECK(l3.success, "Login bob OK");
    int bobId = (int)l3.value;

    std::cout << "\n=== Balance ===\n";
    auto b1 = svc.getBalance(aliceId);
    CHECK(b1.success && b1.value == 0.0, "Alice initial balance = 0");

    std::cout << "\n=== Deposit ===\n";
    auto d1 = svc.deposit(aliceId, 500.0);
    CHECK(d1.success && d1.value == 500.0, "Alice deposit 500");

    auto d2 = svc.deposit(aliceId, -10.0);
    CHECK(!d2.success, "Negative deposit rejected");

    std::cout << "\n=== Withdraw ===\n";
    auto w1 = svc.withdraw(aliceId, 100.0);
    CHECK(w1.success && w1.value == 400.0, "Alice withdraw 100 → balance 400");

    auto w2 = svc.withdraw(aliceId, 9999.0);
    CHECK(!w2.success, "Overdraft rejected");

    std::cout << "\n=== Transfer ===\n";
    auto t1 = svc.transferByUsername("alice", "bob", 150.0);
    CHECK(t1.success, "Transfer alice→bob 150");
    CHECK(t1.value == 250.0, "Alice balance after transfer = 250");

    auto bBob = svc.getBalance(bobId);
    CHECK(bBob.success && bBob.value == 150.0, "Bob balance after transfer = 150");

    auto t2 = svc.transferByUsername("alice", "alice", 10.0);
    CHECK(!t2.success, "Self-transfer rejected");

    auto t3 = svc.transferByUsername("alice", "nobody", 10.0);
    CHECK(!t3.success, "Transfer to unknown user rejected");

    std::cout << "\n✅ All tests passed!\n\n";
    DatabaseManager::getInstance().close();
    remove(testDb);
    return 0;
}
