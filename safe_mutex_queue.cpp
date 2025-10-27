#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <mutex>
#include <condition_variable>

// SAFE SHARED DATA STRUCTURE
struct SafeMessageQueue {
private:
    std::vector<int> messages;
    bool producer_finished = false;
    mutable std::mutex mtx;
    std::condition_variable cv;
    
public:
    void push(int value) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            messages.push_back(value);
        }
        cv.notify_one(); // Notify waiting consumer
    }
    
    bool pop(int& value) {
        std::unique_lock<std::mutex> lock(mtx);
        
        // Wait until there's a message or producer is finished
        cv.wait(lock, [this]() { 
            return !messages.empty() || producer_finished; 
        });
        
        if (!messages.empty()) {
            value = messages.back();
            messages.pop_back();
            return true;
        }
        return false; // No messages and producer finished
    }
    
    void set_producer_finished() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            producer_finished = true;
        }
        cv.notify_all(); // Notify all waiting threads
    }
    
    bool is_finished() const {
        std::lock_guard<std::mutex> lock(mtx);
        return producer_finished && messages.empty();
    }
};

// GLOBAL SAFE SHARED VARIABLE
SafeMessageQueue safe_queue;

void safe_producer_thread() {
    std::cout << "Producer started...\n";
    
    for (int i = 0; i < 10; ++i) {
        safe_queue.push(i);
        std::cout << "Produced: " << i << std::endl;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    
    safe_queue.set_producer_finished();
    std::cout << "Producer finished.\n";
}

void safe_consumer_thread() {
    std::cout << "Consumer started...\n";
    int value;
    int consumed_count = 0;
    
    while (true) {
        if (safe_queue.pop(value)) {
            std::cout << "Consumed: " << value << std::endl;
            consumed_count++;
        } else {
            // pop() returned false, meaning no messages and producer finished
            break;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    
    std::cout << "Consumer finished. Total consumed: " << consumed_count << std::endl;
}

// ALTERNATIVE: Using RAII and more modern approach
class ThreadSafeCounter {
private:
    int count = 0;
    mutable std::mutex mtx;
    
public:
    void increment() {
        std::lock_guard<std::mutex> lock(mtx);
        ++count;
    }
    
    int get_count() const {
        std::lock_guard<std::mutex> lock(mtx);
        return count;
    }
    
    // Example of a more complex operation that needs to be atomic
    void reset() {
        std::lock_guard<std::mutex> lock(mtx);
        count = 0;
    }
};

ThreadSafeCounter safe_counter;

void safe_racing_thread(int id) {
    for (int i = 0; i < 1000; ++i) {
        safe_counter.increment();
    }
    std::cout << "Thread " << id << " finished" << std::endl;
}

int main() {
    std::cout << "=== SAFE MESSAGE PASSING DEMO ===" << std::endl;
    std::cout << "Using proper synchronization:\n";
    std::cout << "- Mutexes for exclusive access\n";
    std::cout << "- Condition variables for signaling\n";
    std::cout << "- Lock guards for RAII\n" << std::endl;
    
    // Test 1: Safe message queue
    std::thread producer(safe_producer_thread);
    std::thread consumer(safe_consumer_thread);
    
    producer.join();
    consumer.join();
    
    std::cout << "\n=== SAFE COUNTER DEMONSTRATION ===" << std::endl;
    
    // Test 2: Safe counter
    std::thread t1(safe_racing_thread, 1);
    std::thread t2(safe_racing_thread, 2);
    std::thread t3(safe_racing_thread, 3);
    
    t1.join();
    t2.join();
    t3.join();
    
    std::cout << "Final count: " << safe_counter.get_count() 
              << " (correctly 3000 - no data races!)" << std::endl;
    
    return 0;
}