#include <iostream>
#include <thread>
#include <atomic>
#include <vector>

// CLASSIC DATA RACE EXAMPLE
class UnsafeCounter {
private:
    int count = 0; // NOT atomic - this will cause data race!
    
public:
    void increment() {
        // UNSAFE: Non-atomic operation on shared data
        ++count; // This is NOT thread-safe!
    }
    
    int get_count() const {
        return count;
    }
};

UnsafeCounter unsafe_counter;

void racing_thread(int id) {
    for (int i = 0; i < 1000; ++i) {
        unsafe_counter.increment();
    }
    std::cout << "Thread " << id << " finished" << std::endl;
}

int main() {
    std::cout << "=== DATA RACE DEMONSTRATION ===" << std::endl;
    
    std::thread t1(racing_thread, 1);
    std::thread t2(racing_thread, 2);
    std::thread t3(racing_thread, 3);
    
    t1.join();
    t2.join();
    t3.join();
    
    // The final count will likely NOT be 3000 due to data races
    std::cout << "Final count: " << unsafe_counter.get_count() 
              << " (should be 3000, but data races corrupted the result!)" << std::endl;
    
    return 0;
}