#include <iostream>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <string>
#include <random>

// 🎯 Podstawowa thread-safe kolejka wiadomości
template<typename T>
class MessageQueue {
private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    bool shutdown_ = false;
    
public:
    // Dodaj wiadomość do kolejki
    void push(T message) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (shutdown_) {
                throw std::runtime_error("Cannot push to shutdown queue");
            }
            queue_.push(std::move(message));
        }
        condition_.notify_one();
    }
    
    // Spróbuj pobrać wiadomość (non-blocking)
    bool try_pop(T& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty() || shutdown_) {
            return false;
        }
        message = std::move(queue_.front());
        queue_.pop();
        return true;
    }
    
    // Czekaj na wiadomość (blocking)
    bool pop(T& message) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this]() { 
            return !queue_.empty() || shutdown_; 
        });
        
        if (!queue_.empty()) {
            message = std::move(queue_.front());
            queue_.pop();
            return true;
        }
        return false; // Shutdown with empty queue
    }
    
    // Rozmiar kolejki
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    // Czy pusta
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
    // Zamknij kolejkę (wake all waiting threads)
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            shutdown_ = true;
        }
        condition_.notify_all();
    }
};

// 📨 Typy wiadomości
struct Message {
    int id;
    std::string content;
    std::string type;
    
    std::string to_string() const {
        return "Message[" + std::to_string(id) + "]: " + type + " - " + content;
    }
};

// 👤 Producer - Producent wiadomości
class MessageProducer {
private:
    MessageQueue<Message>& queue_;
    int message_id_ = 0;
    
public:
    MessageProducer(MessageQueue<Message>& queue) : queue_(queue) {}
    
    void produce(const std::string& type, const std::string& content) {
        Message msg{++message_id_, content, type};
        queue_.push(msg);
        std::cout << "📤 Produced: " << msg.to_string() << std::endl;
    }
    
    void run(int count) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(100, 500);
        
        for (int i = 0; i < count; ++i) {
            std::string types[] = {"INFO", "WARNING", "ERROR", "DEBUG"};
            std::string contents[] = {
                "System started", "User logged in", "Database updated", 
                "File saved", "Network connected", "Backup completed"
            };
            
            std::string type = types[i % 4];
            std::string content = contents[i % 6] + " #" + std::to_string(i);
            
            produce(type, content);
            std::this_thread::sleep_for(std::chrono::milliseconds(dis(gen)));
        }
        
        std::cout << "✅ Producer finished!" << std::endl;
    }
};

// 👥 Consumer - Konsument wiadomości
class MessageConsumer {
private:
    MessageQueue<Message>& queue_;
    std::string name_;
    bool running_ = false;
    
public:
    MessageConsumer(MessageQueue<Message>& queue, const std::string& name) 
        : queue_(queue), name_(name) {}
    
    void process_message(const Message& msg) {
        // Symulacja przetwarzania
        std::cout << "📥 " << name_ << " processing: " << msg.to_string() << std::endl;
        
        // Różne czasy przetwarzania w zależności od typu
        if (msg.type == "ERROR") {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        } else if (msg.type == "WARNING") {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        std::cout << "✅ " << name_ << " finished: " << msg.to_string() << std::endl;
    }
    
    void run() {
        running_ = true;
        Message msg;
        
        while (running_) {
            if (queue_.pop(msg)) {
                process_message(msg);
            } else {
                // Queue shutdown
                break;
            }
        }
        
        std::cout << "🛑 " << name_ << " stopped!" << std::endl;
    }
    
    void stop() {
        running_ = false;
    }
};

int main() {
    std::cout << "=== MESSAGE QUEUE PATTERN DEMO ===" << std::endl;
    
    // Tworzymy kolejkę
    MessageQueue<Message> queue;
    
    // Tworzymy producentów i konsumentów
    MessageProducer producer1(queue);
    MessageProducer producer2(queue);
    
    MessageConsumer consumer1(queue, "Consumer-1");
    MessageConsumer consumer2(queue, "Consumer-2");
    MessageConsumer consumer3(queue, "Consumer-3");
    
    // Uruchamiamy konsumentów w wątkach
    std::cout << "\n=== STARTING CONSUMERS ===" << std::endl;
    std::thread consumer_thread1([&consumer1]() { consumer1.run(); });
    std::thread consumer_thread2([&consumer2]() { consumer2.run(); });
    std::thread consumer_thread3([&consumer3]() { consumer3.run(); });
    
    // Dajemy czas konsumentom na start
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    // Uruchamiamy producentów
    std::cout << "\n=== STARTING PRODUCERS ===" << std::endl;
    std::thread producer_thread1([&producer1]() { producer1.run(10); });
    std::thread producer_thread2([&producer2]() { producer2.run(8); });
    
    // Czekamy na producentów
    producer_thread1.join();
    producer_thread2.join();
    
    // Dodatkowe oczekiwanie na przetworzenie wszystkich wiadomości
    std::cout << "\n=== WAITING FOR QUEUE TO EMPTY ===" << std::endl;
    while (!queue.empty()) {
        std::cout << "Messages in queue: " << queue.size() << " - waiting..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    // Zatrzymujemy konsumentów
    std::cout << "\n=== SHUTTING DOWN ===" << std::endl;
    queue.shutdown();
    consumer1.stop();
    consumer2.stop();
    consumer3.stop();
    
    consumer_thread1.join();
    consumer_thread2.join();
    consumer_thread3.join();
    
    std::cout << "\n=== DEMO FINISHED ===" << std::endl;
    return 0;
}