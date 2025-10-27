#include <iostream>
#include <thread>
#include <vector>
#include <chrono>

// UNSAFE SHARED DATA STRUCTURE
struct UnsafeMessageQueue {
    std::vector<int> messages;
    bool producer_finished = false;
    
    // UNSAFE: No synchronization whatsoever
    void push(int value) {
        messages.push_back(value);
    }
    
    // UNSAFE: No synchronization whatsoever  
    bool pop(int& value) {
        if (!messages.empty()) {
            value = messages.back(); // UNSAFE: reading while producer might be writing
            messages.pop_back();     // UNSAFE: modifying while producer might be modifying
            return true;
        }
        return false;
    }
};

// GLOBAL UNSAFE SHARED VARIABLE
UnsafeMessageQueue unsafe_queue;

void producer_thread() {
    std::cout << "Producer started...\n";
    
    for (int i = 0; i < 100; ++i) {
        // UNSAFE: Modifying shared data without lock
        unsafe_queue.push(i);
        std::cout << "Produced: " << i << std::endl;
        
        // Simulate some work
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
    }
    
    // UNSAFE: Setting flag without synchronization
    unsafe_queue.producer_finished = true;
    std::cout << "Producer finished.\n";
}

void consumer_thread() {
    std::cout << "Consumer started...\n";
    int value;
    
    while (true) {
        // UNSAFE: Reading shared flag without synchronization
        if (unsafe_queue.producer_finished && unsafe_queue.messages.empty()) {
            break;
        }
        
        // UNSAFE: Accessing shared data without lock
        if (unsafe_queue.pop(value)) {
            std::cout << "Consumed: " << value << std::endl;
        }
        
        // Simulate some work
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    
    std::cout << "Consumer finished.\n";
}

int main() {
    std::cout << "=== UNSAFE MESSAGE PASSING DEMO ===" << std::endl;
    std::cout << "This program contains multiple concurrency bugs:\n";
    std::cout << "- Race conditions\n"; 
    std::cout << "- Data races\n";
    std::cout << "- Possible deadlocks\n";
    std::cout << "- Inconsistent state views\n" << std::endl;
    
    std::thread producer(producer_thread);
    std::thread consumer(consumer_thread);
    
    producer.join();
    consumer.join();
    
    std::cout << "Program completed (might have crashed or produced wrong results!)" << std::endl;
    return 0;
}