#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include "DatabaseManager.h"
#include "Repository.h"
#include "BankService.h"

static void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static void pause() {
    std::cout << "\n  Premi INVIO per continuare...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

static void printBanner() {
    std::cout << R"(
  ╔══════════════════════════════════════════╗
  ║     🏦  C++ SQLite Banking System 🏦     ║
  ╚══════════════════════════════════════════╝
)";
}

static void printResult(const ServiceResult& r) {
    if (r.success)
        std::cout << "\n  ✅  " << r.message << "\n";
    else
        std::cout << "\n  ❌  " << r.message << "\n";
}

static std::string readLine(const std::string& prompt) {
    std::string s;
    std::cout << "  " << prompt;
    std::getline(std::cin, s);
    return s;
}

static double readDouble(const std::string& prompt) {
    double v = 0.0;
    std::cout << "  " << prompt;
    while (!(std::cin >> v)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  Valore non valido. Riprova: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return v;
}

void menuLoggedIn(BankService& svc, const std::string& username, int userId) {
    while (true) {
        clearScreen();
        printBanner();

        auto bal = svc.getBalance(userId);
        std::cout << "\n  👤 " << username
                  << "  │  Saldo: €"
                  << std::fixed << std::setprecision(2) << bal.value << "\n"
                  << "\n  ── Operazioni ──\n"
                  << "  1. Deposita\n"
                  << "  2. Preleva\n"
                  << "  3. Bonifico\n"
                  << "  4. Visualizza saldo\n"
                  << "  0. Logout\n\n";

        std::string op = readLine("Scelta: ");

        if (op == "0") break;

        if (op == "1") {
            double amount = readDouble("Importo da depositare (€): ");
            printResult(svc.deposit(userId, amount));
            pause();
        } else if (op == "2") {
            double amount = readDouble("Importo da prelevare (€): ");
            printResult(svc.withdraw(userId, amount));
            pause();
        } else if (op == "3") {
            std::string recipient = readLine("Username destinatario: ");
            double amount = readDouble("Importo da trasferire (€): ");
            printResult(svc.transferByUsername(username, recipient, amount));
            pause();
        } else if (op == "4") {
            printResult(svc.getBalance(userId));
            pause();
        } else {
            std::cout << "\n  Scelta non valida.\n";
            pause();
        }
    }
}

void menuGuest(BankService& svc) {
    while (true) {
        clearScreen();
        printBanner();
        std::cout << "\n  ── Menu Principale ──\n"
                  << "  1. Registrati\n"
                  << "  2. Accedi\n"
                  << "  0. Esci\n\n";

        std::string choice = readLine("Scelta: ");

        if (choice == "0") {
            std::cout << "\n  Arrivederci!\n\n";
            return;
        }

        if (choice == "1") {
            std::cout << "\n  ── Registrazione ──\n";
            std::string user = readLine("Username: ");
            std::string pass = readLine("Password: ");
            printResult(svc.registerUser(user, pass));
            pause();
        } else if (choice == "2") {
            std::cout << "\n  ── Login ──\n";
            std::string user = readLine("Username: ");
            std::string pass = readLine("Password: ");

            auto res = svc.login(user, pass);
            printResult(res);

            if (res.success)
                menuLoggedIn(svc, user, static_cast<int>(res.value));
            else
                pause();
        } else {
            std::cout << "\n  Scelta non valida.\n";
            pause();
        }
    }
}

int main() {
    try {
        // Il db viene creato nella root del progetto;
        // lo schema viene letto da db/schema.sql
        DatabaseManager::getInstance().initialize("bank.db", "db/schema.sql");

        Repository  repo(DatabaseManager::getInstance().getConnection());
        BankService svc(repo);

        menuGuest(svc);

        DatabaseManager::getInstance().close();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n[FATAL] " << e.what() << "\n";
        return 1;
    }
}