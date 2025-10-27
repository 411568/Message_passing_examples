#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>
#include <mutex>
#include <thread>
#include <chrono>

// 📨 Podstawowa wiadomość
struct Message {
    std::string topic;
    std::string content;
    std::string sender;
    
    std::string to_string() const {
        return "[" + topic + "] from " + sender + ": " + content;
    }
};

// 🎯 Prosty Message Broker
class MessageBroker {
private:
    std::unordered_map<std::string, std::vector<std::function<void(const Message&)>>> subscribers_;
    std::mutex mutex_;
    
public:
    // 📥 Subskrybuj temat
    void subscribe(const std::string& topic, std::function<void(const Message&)> callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        subscribers_[topic].push_back(callback);
        std::cout << "➕ New subscriber to topic: " << topic << std::endl;
    }
    
    // 📤 Opublikuj wiadomość
    void publish(const Message& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "📤 Publishing: " << message.to_string() << std::endl;
        
        auto it = subscribers_.find(message.topic);
        if (it != subscribers_.end()) {
            for (auto& callback : it->second) {
                callback(message);
            }
        }
        
        // Broadcast do wszystkich subskrybentów '*'
        auto broadcast_it = subscribers_.find("*");
        if (broadcast_it != subscribers_.end()) {
            for (auto& callback : broadcast_it->second) {
                callback(message);
            }
        }
    }
    
    // 🗑️ Wyczyść subskrypcje
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        subscribers_.clear();
    }
};

// 👤 Komponenty systemu
class EmailService {
private:
    std::string name_;
public:
    EmailService(const std::string& name) : name_(name) {}
    
    void send_email(const Message& msg) {
        std::cout << "📧 " << name_ << " sending email: " << msg.content << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
};

class NotificationService {
public:
    void push_notification(const Message& msg) {
        std::cout << "📱 Push notification: " << msg.content << std::endl;
    }
};

class Logger {
public:
    void log_message(const Message& msg) {
        std::cout << "📝 LOG: " << msg.sender << " -> " << msg.topic << ": " << msg.content << std::endl;
    }
};

class Analytics {
public:
    void track_event(const Message& msg) {
        std::cout << "📊 Analytics: Tracking " << msg.topic << " event" << std::endl;
    }
};

int main() {
    std::cout << "=== MESSAGE BROKER PATTERN ===" << std::endl;
    
    // Tworzymy brokera
    MessageBroker broker;
    
    // Tworzymy serwisy
    EmailService email_service("Gmail");
    NotificationService notification_service;
    Logger logger;
    Analytics analytics;
    
    // 🔗 Konfigurujemy subskrypcje
    broker.subscribe("user.registered", [&email_service](const Message& msg) {
        email_service.send_email(msg);
    });
    
    broker.subscribe("user.registered", [&notification_service](const Message& msg) {
        notification_service.push_notification(msg);
    });
    
    broker.subscribe("order.created", [&email_service](const Message& msg) {
        email_service.send_email(msg);
    });
    
    broker.subscribe("payment.completed", [&notification_service](const Message& msg) {
        notification_service.push_notification(msg);
    });
    
    // Logger subskrybuje wszystkie wiadomości
    broker.subscribe("*", [&logger](const Message& msg) {
        logger.log_message(msg);
    });
    
    // Analytics subskrybuje wybrane tematy
    broker.subscribe("user.*", [&analytics](const Message& msg) {
        analytics.track_event(msg);
    });
    
    broker.subscribe("order.*", [&analytics](const Message& msg) {
        analytics.track_event(msg);
    });
    
    // 📤 Publikujemy wiadomości
    std::cout << "\n=== PUBLISHING MESSAGES ===" << std::endl;
    
    broker.publish(Message{"user.registered", "Welcome John Doe!", "Auth-Service"});
    broker.publish(Message{"order.created", "Order #12345 created", "Order-Service"});
    broker.publish(Message{"payment.completed", "Payment for order #12345", "Payment-Service"});
    broker.publish(Message{"user.updated", "Profile updated", "User-Service"});
    
    std::cout << "\n=== DEMO FINISHED ===" << std::endl;
    return 0;
}