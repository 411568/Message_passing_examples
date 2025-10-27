#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <memory>

// 🎯 Prosty Event Bus bez zależności
class EventBus {
private:
    std::vector<std::function<void(const std::string&)>> subscribers_;

public:
    // Metoda do subskrybowania
    void subscribe(std::function<void(const std::string&)> callback) {
        subscribers_.push_back(callback);
        std::cout << "➕ New subscriber added! Total: " << subscribers_.size() << std::endl;
    }
    
    // Metoda do publikowania
    void publish(const std::string& message) {
        std::cout << "📤 Publishing: " << message << std::endl;
        for (auto& subscriber : subscribers_) {
            subscriber(message);
        }
    }
    
    // Ilość subskrybentów
    size_t subscriber_count() const {
        return subscribers_.size();
    }
};

// 👥 Subskrybenci
class EmailService {
private:
    std::string name_;
public:
    EmailService(const std::string& name) : name_(name) {}
    
    void send_email(const std::string& message) {
        std::cout << "📧 " << name_ << " sending email: " << message << std::endl;
    }
};

class SmsService {
public:
    void send_sms(const std::string& message) {
        std::cout << "📱 SMS sent: " << message << std::endl;
    }
};

class Logger {
public:
    void log(const std::string& message) {
        std::cout << "📝 LOG: " << message << std::endl;
    }
};

int main() {
    // Tworzymy event bus
    EventBus bus;
    
    // Tworzymy serwisy
    EmailService email_service("Gmail");
    SmsService sms_service;
    Logger logger;
    
    // 🔗 Subskrybujemy
    bus.subscribe([&email_service](const std::string& msg) {
        email_service.send_email(msg);
    });
    
    bus.subscribe([&sms_service](const std::string& msg) {
        sms_service.send_sms(msg);
    });
    
    bus.subscribe([&logger](const std::string& msg) {
        logger.log(msg);
    });
    
    // Dodajemy bezpośrednio lambdę
    bus.subscribe([](const std::string& msg) {
        std::cout << "🔔 Direct notification: " << msg << std::endl;
    });
    
    // 📤 Publikujemy wiadomości
    std::cout << "\n=== PUBLISHING MESSAGES ===" << std::endl;
    std::cout << "Subscribers: " << bus.subscriber_count() << std::endl;
    
    bus.publish("Hello World!");
    bus.publish("Server started successfully");
    bus.publish("User John logged in");
    
    std::cout << "\n=== DEMO FINISHED ===" << std::endl;
    
    return 0;
}