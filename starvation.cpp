#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <vector>

std::mutex resource_mutex;
int shared_resource = 0;
const int WORK_COUNT = 20;

// "Chciwy" wątek który długo trzyma lock
void greedy_worker(int id) {
    for (int i = 0; i < WORK_COUNT; ++i) {
        {
            std::lock_guard<std::mutex> lock(resource_mutex);
            std::cout << "Greedy Worker " << id << " pracuje... (zasób: " 
                      << shared_resource << ")" << std::endl;
            
            // SYMULACJA DŁUGIEJ PRACY Z TRZYMANIEM LOCKA
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            
            shared_resource++;
            std::cout << "Greedy Worker " << id << " skończył. (nowy zasób: " 
                      << shared_resource << ")" << std::endl;
        }
        
        // Krótka przerwa między pracami
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// "Uprzejmy" wątek który szybko oddaje lock
void polite_worker(int id) {
    int completed_work = 0;
    
    for (int i = 0; i < WORK_COUNT; ++i) {
        {
            std::lock_guard<std::mutex> lock(resource_mutex);
            std::cout << "Polite Worker " << id << " pracuje... (zasób: " 
                      << shared_resource << ")" << std::endl;
            
            // SYMULACJA KRÓTKIEJ PRACY
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            
            shared_resource++;
            completed_work++;
            std::cout << "Polite Worker " << id << " skończył. (nowy zasób: " 
                      << shared_resource << ") [ukończone: " << completed_work << "/" << WORK_COUNT << "]" << std::endl;
        }
        
        // Dłuższa przerwa - "uprzejmy" wątek czeka dłużej
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    std::cout << "=== Polite Worker " << id << " FINISHED! Ukończone: " 
              << completed_work << "/" << WORK_COUNT << " ===" << std::endl;
}

int main() {
    std::cout << "=== DEMONSTRACJA 1: Greedy vs Polite Workers ===" << std::endl;
    
    std::thread greedy1(greedy_worker, 1);
    std::thread greedy2(greedy_worker, 2);
    std::thread polite1(polite_worker, 1);
    
    greedy1.join();
    greedy2.join();
    polite1.join();
    
    std::cout << "Finalna wartość zasobu: " << shared_resource << std::endl;
}