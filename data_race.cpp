#include <iostream>
#include <thread>
#include <vector>

// 🚨 KLASYCZNY DATA RACE
class UnsafeBankAccount {
private:
    int balance = 100;
public:
    void withdraw(int amount) {
        // ❌ DATA RACE: odczyt → modyfikacja → zapis
        if (balance >= amount) {
            // TU może wejść drugi wątek i zmienić balance!
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            balance -= amount;
        }
    }
    
    int get_balance() { return balance; }
};

UnsafeBankAccount account;

void unsafe_client(int id) {
    for (int i = 0; i < 5; ++i) {
        account.withdraw(20);
        std::cout << "Klient " << id << " wypłacił 20" << std::endl;
    }
}

int main() {
    std::thread t1(unsafe_client, 1);
    std::thread t2(unsafe_client, 2);
    
    t1.join();
    t2.join();
    
    // BALANS BĘDZIE NIEPOPRAWNY! Może być ujemny!
    std::cout << "Final balance: " << account.get_balance() << std::endl;
    return 0;
}