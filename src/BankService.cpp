#include "BankService.h"
#include "DatabaseManager.h"
#include <functional>
#include <sstream>
#include <iomanip>
#include <stdexcept>

// ── Password hashing (placeholder – sostituire con libsodium/bcrypt in produzione) ─

std::string BankService::hashPassword(const std::string& password) const {
    std::size_t h = std::hash<std::string>{}(password + "banking_salt_2024");
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << h;
    return oss.str();
}

// ── Transaction helpers ───────────────────────────────────────────────────────

sqlite3* BankService::db() const {
    return DatabaseManager::getInstance().getConnection();
}

void BankService::beginTransaction() {
    char* err = nullptr;
    sqlite3_exec(db(), "BEGIN;", nullptr, nullptr, &err);
    sqlite3_free(err);
}

void BankService::commitTransaction() {
    char* err = nullptr;
    sqlite3_exec(db(), "COMMIT;", nullptr, nullptr, &err);
    sqlite3_free(err);
}

void BankService::rollbackTransaction() {
    char* err = nullptr;
    sqlite3_exec(db(), "ROLLBACK;", nullptr, nullptr, &err);
    sqlite3_free(err);
}

// ── RegisterUser ──────────────────────────────────────────────────────────────

ServiceResult BankService::registerUser(const std::string& username,
                                         const std::string& password) {
    if (username.empty() || password.empty())
        return ServiceResult::fail("Username e password non possono essere vuoti.");

    if (repo_.findUserByUsername(username))
        return ServiceResult::fail("Username '" + username + "' gia' in uso.");

    beginTransaction();
    try {
        if (!repo_.insertUser(username, hashPassword(password))) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nella creazione dell'utente.");
        }

        auto user = repo_.findUserByUsername(username);
        if (!user) {
            rollbackTransaction();
            return ServiceResult::fail("Errore interno: utente non trovato dopo inserimento.");
        }

        if (!repo_.insertAccount(user->id, 0.0)) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nella creazione del conto.");
        }

        commitTransaction();
        return ServiceResult::ok("Utente '" + username + "' registrato con successo.");
    } catch (const std::exception& e) {
        rollbackTransaction();
        return ServiceResult::fail(std::string("Registrazione fallita: ") + e.what());
    }
}

// ── Login ─────────────────────────────────────────────────────────────────────

ServiceResult BankService::login(const std::string& username,
                                  const std::string& password) {
    auto user = repo_.findUserByUsername(username);
    if (!user)
        return ServiceResult::fail("Username o password errati.");

    if (user->passwordHash != hashPassword(password))
        return ServiceResult::fail("Username o password errati.");

    return ServiceResult::ok("Login effettuato. Benvenuto, " + username + "!",
                             static_cast<double>(user->id));
}

// ── Deposit ───────────────────────────────────────────────────────────────────

ServiceResult BankService::deposit(int userId, double amount) {
    if (amount <= 0)
        return ServiceResult::fail("L'importo deve essere positivo.");

    auto account = repo_.findAccountByUserId(userId);
    if (!account)
        return ServiceResult::fail("Conto non trovato.");

    double newBalance = account->balance + amount;

    beginTransaction();
    try {
        if (!repo_.updateBalance(account->id, newBalance)) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nell'aggiornamento del saldo.");
        }
        repo_.recordTransaction(-1, account->id, amount);
        commitTransaction();
        return ServiceResult::ok("Depositati €" + std::to_string(amount) +
                                 ". Nuovo saldo: €" + std::to_string(newBalance),
                                 newBalance);
    } catch (...) {
        rollbackTransaction();
        return ServiceResult::fail("Deposito fallito per errore interno.");
    }
}

// ── Withdraw ──────────────────────────────────────────────────────────────────

ServiceResult BankService::withdraw(int userId, double amount) {
    if (amount <= 0)
        return ServiceResult::fail("L'importo deve essere positivo.");

    auto account = repo_.findAccountByUserId(userId);
    if (!account)
        return ServiceResult::fail("Conto non trovato.");

    if (account->balance < amount)
        return ServiceResult::fail("Fondi insufficienti. Saldo: €" +
                                   std::to_string(account->balance));

    double newBalance = account->balance - amount;

    beginTransaction();
    try {
        if (!repo_.updateBalance(account->id, newBalance)) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nell'aggiornamento del saldo.");
        }
        repo_.recordTransaction(account->id, -1, amount);
        commitTransaction();
        return ServiceResult::ok("Prelevati €" + std::to_string(amount) +
                                 ". Nuovo saldo: €" + std::to_string(newBalance),
                                 newBalance);
    } catch (...) {
        rollbackTransaction();
        return ServiceResult::fail("Prelievo fallito per errore interno.");
    }
}

// ── Transfer ──────────────────────────────────────────────────────────────────

ServiceResult BankService::transferByUsername(const std::string& fromUsername,
                                               const std::string& toUsername,
                                               double amount) {
    if (amount <= 0)
        return ServiceResult::fail("L'importo deve essere positivo.");

    if (fromUsername == toUsername)
        return ServiceResult::fail("Non puoi fare un bonifico a te stesso.");

    auto fromUser = repo_.findUserByUsername(fromUsername);
    if (!fromUser) return ServiceResult::fail("Mittente non trovato.");

    auto toUser = repo_.findUserByUsername(toUsername);
    if (!toUser)   return ServiceResult::fail("Destinatario '" + toUsername + "' non trovato.");

    auto fromAcc = repo_.findAccountByUserId(fromUser->id);
    auto toAcc   = repo_.findAccountByUserId(toUser->id);

    if (!fromAcc) return ServiceResult::fail("Conto mittente non trovato.");
    if (!toAcc)   return ServiceResult::fail("Conto destinatario non trovato.");

    if (fromAcc->balance < amount)
        return ServiceResult::fail("Fondi insufficienti. Saldo: €" +
                                   std::to_string(fromAcc->balance));

    beginTransaction();
    try {
        if (!repo_.updateBalance(fromAcc->id, fromAcc->balance - amount)) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nell'addebito del mittente.");
        }
        if (!repo_.updateBalance(toAcc->id, toAcc->balance + amount)) {
            rollbackTransaction();
            return ServiceResult::fail("Errore nell'accredito del destinatario.");
        }
        repo_.recordTransaction(fromAcc->id, toAcc->id, amount);
        commitTransaction();
        return ServiceResult::ok("Bonifico di €" + std::to_string(amount) +
                                 " a " + toUsername + " effettuato.",
                                 fromAcc->balance - amount);
    } catch (...) {
        rollbackTransaction();
        return ServiceResult::fail("Bonifico fallito per errore interno.");
    }
}

// ── GetBalance ────────────────────────────────────────────────────────────────

ServiceResult BankService::getBalance(int userId) {
    auto account = repo_.findAccountByUserId(userId);
    if (!account)
        return ServiceResult::fail("Conto non trovato.");

    return ServiceResult::ok("Saldo attuale: €" + std::to_string(account->balance),
                             account->balance);
}
