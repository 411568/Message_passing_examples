#include <iostream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <atomic>

// --- Interfejs polecenia ---
class Command {
public:
    virtual void execute(int workerId) = 0;
    virtual ~Command() = default;
};

// --- Konkretne polecenie ---
class PrintCommand : public Command {
    std::string message;
public:
    PrintCommand(std::string msg) : message(std::move(msg)) {}
    void execute(int workerId) override {
        std::cout << "Worker " << workerId << ": " << message << std::endl;
    }
};

// --- Kolejka wiadomości wspólna dla wszystkich wątków ---
std::queue<std::unique_ptr<Command>> commandQueue;
std::mutex queueMutex;
std::condition_variable cv;
std::atomic<bool> running{true};

// --- Funkcja wątku roboczego (consumer) ---
void workerThread(int id) {
    while (running) {
        std::unique_ptr<Command> cmd;

        {
            std::unique_lock<std::mutex> lock(queueMutex);
            cv.wait(lock, [] { return !commandQueue.empty() || !running; });
            if (!running) break;
            cmd = std::move(commandQueue.front());
            commandQueue.pop();
        }

        if (cmd) cmd->execute(id);
    }
    std::cout << "Worker " << id << " finished.\n";
}

// --- Główny wątek (producer) ---
int main() {
    std::thread w1(workerThread, 1);
    std::thread w2(workerThread, 2);

    // Wysyłanie kilku komend do kolejki
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        commandQueue.push(std::make_unique<PrintCommand>("Hello\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Processing task A\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Processing task B\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Processing task C\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Processing task D\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Processing task E\n"));
        commandQueue.push(std::make_unique<PrintCommand>("Bye!"));
    }
    cv.notify_all();  // obudź oba wątki

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Zakończenie pracy
    running = false;
    cv.notify_all();

    w1.join();
    w2.join();

    std::cout << "Main: done\n";
    return 0;
}
