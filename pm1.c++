
// pm1.cpp

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

using namespace std::chrono_literals;

// Shared state
std::atomic<bool> up_done{false};           // signals when the up-counter finished
std::mutex cv_mtx;                          // protects the condition variable wait
std::condition_variable cv;                 // signals start of down-counter

std::mutex io_mtx;                          // serialize console output for readability

void count_up(const std::string& label, int start, int end) {
    for (int i = start; i <= end; ++i) {
        {
            std::lock_guard<std::mutex> lock(io_mtx);
            std::cout << label << " " << i << std::endl;
        }
        
        std::this_thread::sleep_for(50ms);
    }
    up_done.store(true, std::memory_order_release);
    cv.notify_one();
}

void count_down(const std::string& label, int start, int end) {
    // Wait until the up-counter completes (up_done == true)
    {
        std::unique_lock<std::mutex> lk(cv_mtx);
        cv.wait(lk, [] { return up_done.load(std::memory_order_acquire); });
    }

    for (int i = start; i >= end; --i) {
        {
            std::lock_guard<std::mutex> lock(io_mtx);
            std::cout << label << " " << i << std::endl;
        }
        std::this_thread::sleep_for(50ms);
    }
}

int main(int argc, char** argv) {
    std::string upLabel = "Up:";
    std::string downLabel = "Down:";
    if (argc >= 2) {
        // Using std::string avoids typical C-string vulnerabilities (overflow, format issues)
        upLabel = std::string(argv[1]) + " Up:";
        downLabel = std::string(argv[1]) + " Down:";
    }

    {
        std::lock_guard<std::mutex> lock(io_mtx);
        std::cout << "Starting counters..." << std::endl;
    }

    std::thread t1(count_up, upLabel, 0, 20);
    std::thread t2(count_down, downLabel, 20, 0);

    t1.join();
    t2.join();

    {
        std::lock_guard<std::mutex> lock(io_mtx);
        std::cout << "All done." << std::endl;
    }
    return 0;
}
