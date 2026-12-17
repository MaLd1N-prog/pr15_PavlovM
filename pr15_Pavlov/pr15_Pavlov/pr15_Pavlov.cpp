#include <iostream>
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <ctime>
using namespace std;

struct BankAccount {
    int accountNumber;
    int balance;
};
struct Files {

};

DWORD WINAPI MutexCreate() {


}

void BinaryFile() {
    ifstream file("account.bin", ios::binary);
    if (!file)
    {

    }
}
int main()
{
    setlocale(LC_ALL, "RU");

    std::cout << "Hello World!\n";
}

