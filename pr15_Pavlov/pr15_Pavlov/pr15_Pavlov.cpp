#include <iostream>
#include <fstream>
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <climits>

using namespace std;

struct BankAccount {
    int accountNumber;
    int balance;
};

const char* ACCOUNT_FILE = "account.bin";
const char* LOG_FILE = "operations.log";
const char* MUTEX_NAME = "Local\\PavlovMutex";

void InitAccountFile() {
    ifstream checkFile(ACCOUNT_FILE, ios::binary);
    if (!checkFile) {
        ofstream outFile(ACCOUNT_FILE, ios::binary);
        BankAccount acc = { 10001, 10000 };
        outFile.write(reinterpret_cast<char*>(&acc), sizeof(BankAccount));
        outFile.close();
    }
    else {
        checkFile.close();
    }
}

void WriteLog(DWORD pid, int startBal, const char* type, int amount, int endBal, const char* status) {
    ofstream log(LOG_FILE, ios::app);
    if (log) {
        log << pid << " | " << startBal << " | " << type << " | " << amount << " | " << endBal << " | " << status << "\n";
        log.close();
    }
}

bool ValidateAccount(const BankAccount& acc) {
    return acc.accountNumber == 10001 && acc.balance >= 0;
}

void PerformOperation(HANDLE hMutex, int mode, int amount, bool isAuto) {
    DWORD pid = GetCurrentProcessId();
    DWORD waitResult = WaitForSingleObject(hMutex, 3000);

    if (waitResult == WAIT_TIMEOUT) {
        cout << "[PID " << pid << "] Ошибка: превышено время ожидания (3000 мс). Операция отменена.\n";
        return;
    }

    if (waitResult != WAIT_OBJECT_0 && waitResult != WAIT_ABANDONED) {
        cout << "[PID " << pid << "] Ошибка захвата мьютекса.\n";
        return;
    }

    InitAccountFile();

    fstream file(ACCOUNT_FILE, ios::binary | ios::in | ios::out);
    BankAccount acc = { 0, 0 };
    file.read(reinterpret_cast<char*>(&acc), sizeof(BankAccount));

    if (waitResult == WAIT_ABANDONED) {
        if (!ValidateAccount(acc)) {
            acc.accountNumber = 10001;
            acc.balance = 10000;
            file.seekp(0, ios::beg);
            file.write(reinterpret_cast<char*>(&acc), sizeof(BankAccount));
        }
    }

    if (mode == 1) {
        cout << "[PID " << pid << "] Счёт №" << acc.accountNumber << " | Текущий баланс: " << acc.balance << " руб.\n";
        file.close();
        ReleaseMutex(hMutex);
        return;
    }

    int startBalance = acc.balance;
    const char* opType = (mode == 2) ? "Пополнение" : "Снятие";

    if (amount <= 0) {
        if (!isAuto) cout << "[PID " << pid << "] Ошибка: сумма должна быть положительной.\n";
        WriteLog(pid, startBalance, opType, amount, startBalance, "Ошибка (некорректная сумма)");
        file.close();
        ReleaseMutex(hMutex);
        return;
    }

    if (mode == 2) {
        if (acc.balance > INT_MAX - amount) {
            if (!isAuto) cout << "[PID " << pid << "] Ошибка: превышен максимальный лимит баланса.\n";
            WriteLog(pid, startBalance, opType, amount, startBalance, "Ошибка (переполнение int)");
        }
        else {
            acc.balance += amount;
            file.seekp(0, ios::beg);
            file.write(reinterpret_cast<char*>(&acc), sizeof(BankAccount));
            cout << "[PID " << pid << "] Пополнение: +" << amount << " | Баланс: " << acc.balance << "\n";
            WriteLog(pid, startBalance, opType, amount, acc.balance, "Успешно");
        }
    }
    else if (mode == 3) {
        if (acc.balance < amount) {
            if (!isAuto) cout << "[PID " << pid << "] Ошибка: недостаточно средств.\n";
            WriteLog(pid, startBalance, opType, amount, startBalance, "Ошибка (недостаточно средств)");
        }
        else {
            acc.balance -= amount;
            file.seekp(0, ios::beg);
            file.write(reinterpret_cast<char*>(&acc), sizeof(BankAccount));
            cout << "[PID " << pid << "] Снятие: -" << amount << " | Баланс: " << acc.balance << "\n";
            WriteLog(pid, startBalance, opType, amount, acc.balance, "Успешно");
        }
    }

    file.close();
    ReleaseMutex(hMutex);
}

int main() {
    setlocale(LC_ALL, "RU");
    srand(static_cast<unsigned int>(time(NULL)) ^ GetCurrentProcessId());

    HANDLE hMutex = CreateMutexA(NULL, FALSE, MUTEX_NAME);
    if (hMutex == NULL) {
        cout << "Критическая ошибка создания мьютекса.\n";
        return 1;
    }

    DWORD waitInit = WaitForSingleObject(hMutex, 3000);
    if (waitInit == WAIT_OBJECT_0 || waitInit == WAIT_ABANDONED) {
        InitAccountFile();
        ReleaseMutex(hMutex);
    }

    int choice = 0;
    while (true) {
        cout << "\n=== Банковский терминал (PID: " << GetCurrentProcessId() << ") ===\n";
        cout << "1. Просмотр баланса\n";
        cout << "2. Пополнение счёта\n";
        cout << "3. Снятие средств\n";
        cout << "4. Автоматический режим (20 операций)\n";
        cout << "0. Выход\n";
        cout << "Выбор: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        if (choice == 0) break;

        if (choice == 1) {
            PerformOperation(hMutex, 1, 0, false);
        }
        else if (choice == 2 || choice == 3) {
            int sum;
            cout << "Введите сумму: ";
            cin >> sum;
            PerformOperation(hMutex, choice, sum, false);
        }
        else if (choice == 4) {
            for (int i = 0; i < 20; i++) {
                int randomMode = (rand() % 2) + 2;
                int randomAmount = (rand() % 901) + 100;
                PerformOperation(hMutex, randomMode, randomAmount, true);
                Sleep((rand() % 401) + 100);
            }
            cout << "Автоматические операции завершены.\n";
        }
    }

    CloseHandle(hMutex);
    return 0;
}
