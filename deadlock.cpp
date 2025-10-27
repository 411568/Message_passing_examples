#include <iostream>
#include <thread>
#include <mutex>

std::mutex mutexA;
std::mutex mutexB;

void thread1() {
    std::cout << "Thread1: Locking mutexA..." << std::endl;
    std::lock_guard<std::mutex> lockA(mutexA);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "Thread1: Trying to lock mutexB..." << std::endl;
    std::lock_guard<std::mutex> lockB(mutexB); // ❌ DEADLOCK!
    
    std::cout << "Thread1: Got both locks!" << std::endl;
}

void thread2() {
    std::cout << "Thread2: Locking mutexB..." << std::endl;
    std::lock_guard<std::mutex> lockB(mutexB);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "Thread2: Trying to lock mutexA..." << std::endl;
    std::lock_guard<std::mutex> lockA(mutexA); // ❌ DEADLOCK!
    
    std::cout << "Thread2: Got both locks!" << std::endl;
}

int main() {
    std::thread t1(thread1);
    std::thread t2(thread2);
    
    t1.join();
    t2.join(); // PROGRAM ZAWSYPI W TYM MIEJSCU!
    
    return 0;
}