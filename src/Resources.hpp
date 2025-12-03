#pragma once
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

struct Task {
    int id;
    std::string title;
    int duration_ms;            
    std::atomic<bool> finished; 

    Task(int i, std::string t, int d)
        : id(i), title(std::move(t)), duration_ms(d), finished(false) {}
};

template<typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() : closed(false) {}

    void push(T value) {
        std::lock_guard<std::mutex> lk(m);
        if (closed) return;
        q.push(std::move(value));
        cv.notify_one();
    }

    T pop() {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [this]() { return !q.empty() || closed; });
        if (q.empty()) return T();
        T val = std::move(q.front());
        q.pop();
        return val;
    }

    void shutdown() {
        {
            std::lock_guard<std::mutex> lk(m);
            closed = true;
        }
        cv.notify_all();
    }

    bool empty() {
        std::lock_guard<std::mutex> lk(m);
        return q.empty();
    }

private:
    std::queue<T> q;
    std::mutex m;
    std::condition_variable cv;
    bool closed;
};
