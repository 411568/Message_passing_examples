#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <chrono>
#include <string>

// 📨 Struktury wiadomości
struct Request {
    int id;
    std::string data;
    std::string reply_to; // Kolejka na odpowiedź
};

struct Reply {
    int request_id;
    std::string result;
    bool success;
};

// 🎯 Kolejka request-reply
class RequestReplyQueue {
private:
    std::queue<Request> requests_;
    std::mutex request_mutex_;
    std::condition_variable request_cv_;
    
    std::queue<Reply> replies_;
    std::mutex reply_mutex_;
    std::condition_variable reply_cv_;
    
    bool shutdown_ = false;

public:
    // 📤 Wyślij request
    void send_request(const Request& req) {
        {
            std::lock_guard<std::mutex> lock(request_mutex_);
            requests_.push(req);
        }
        request_cv_.notify_one();
    }

    // 📥 Odbierz request (serwer)
    bool receive_request(Request& req) {
        std::unique_lock<std::mutex> lock(request_mutex_);
        request_cv_.wait(lock, [this]() { 
            return !requests_.empty() || shutdown_; 
        });
        
        if (!requests_.empty()) {
            req = requests_.front();
            requests_.pop();
            return true;
        }
        return false;
    }

    // 📤 Wyślij odpowiedź
    void send_reply(const Reply& reply) {
        {
            std::lock_guard<std::mutex> lock(reply_mutex_);
            replies_.push(reply);
        }
        reply_cv_.notify_one();
    }

    // 📥 Odbierz odpowiedź (klient)
    bool receive_reply(int request_id, Reply& reply) {
        std::unique_lock<std::mutex> lock(reply_mutex_);
        
        // Szukamy odpowiedzi dla konkretnego request_id
        auto pred = [this, request_id]() {
            if (shutdown_) return true;
            
            // Sprawdzamy czy jest odpowiedź dla naszego request_id
            std::queue<Reply> temp = replies_;
            while (!temp.empty()) {
                if (temp.front().request_id == request_id) {
                    return true;
                }
                temp.pop();
            }
            return false;
        };
        
        reply_cv_.wait(lock, pred);
        
        if (shutdown_) return false;
        
        // Znajdź i usuń naszą odpowiedź
        std::queue<Reply> temp;
        bool found = false;
        
        while (!replies_.empty()) {
            Reply r = replies_.front();
            replies_.pop();
            
            if (r.request_id == request_id && !found) {
                reply = r;
                found = true;
            } else {
                temp.push(r);
            }
        }
        
        replies_ = temp;
        return found;
    }

    void shutdown() {
        shutdown_ = true;
        request_cv_.notify_all();
        reply_cv_.notify_all();
    }
};

// 🖥️ Serwer - przetwarza requesty
class Server {
private:
    RequestReplyQueue& queue_;
    
public:
    Server(RequestReplyQueue& queue) : queue_(queue) {}
    
    void run() {
        Request req;
        while (queue_.receive_request(req)) {
            std::cout << "🖥️  Server processing: " << req.data << std::endl;
            
            // Symulacja przetwarzania
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            // Przygotuj odpowiedź
            Reply reply;
            reply.request_id = req.id;
            reply.result = "Processed: " + req.data;
            reply.success = true;
            
            // Wyślij odpowiedź
            queue_.send_reply(reply);
            std::cout << "🖥️  Server sent reply for ID: " << req.id << std::endl;
        }
    }
};

// 💻 Klient - wysyła requesty i czeka na odpowiedzi
class Client {
private:
    RequestReplyQueue& queue_;
    int next_id_ = 0;
    
public:
    Client(RequestReplyQueue& queue) : queue_(queue) {}
    
    std::string send_request(const std::string& data) {
        Request req;
        req.id = ++next_id_;
        req.data = data;
        
        std::cout << "💻 Client sending request ID: " << req.id << " - " << data << std::endl;
        
        queue_.send_request(req);
        
        // Czekaj na odpowiedź
        Reply reply;
        if (queue_.receive_reply(req.id, reply)) {
            std::cout << "💻 Client received reply: " << reply.result << std::endl;
            return reply.result;
        }
        
        return "ERROR: No reply received";
    }
};

int main() {
    std::cout << "=== REQUEST-REPLY PATTERN ===" << std::endl;
    
    RequestReplyQueue queue;
    Server server(queue);
    Client client(queue);
    
    // Uruchom serwer w tle
    std::thread server_thread([&server]() {
        server.run();
    });
    
    // Klient wysyła requesty
    std::thread client_thread([&client]() {
        client.send_request("Hello World!");
        client.send_request("Calculate 2+2");
        client.send_request("Get user data");
        client.send_request("Shutdown");
    });
    
    client_thread.join();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    queue.shutdown();
    server_thread.join();
    
    std::cout << "=== DEMO FINISHED ===" << std::endl;
    return 0;
}