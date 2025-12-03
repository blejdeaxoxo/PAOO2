#pragma once
#include "Resources.hpp"
#include <vector>
#include <memory>
#include <thread>
#include <mutex>

class TaskManager {
public:
    TaskManager(int workerCount);
    ~TaskManager();

    void addTask(const std::string& title, int duration_ms);
    void completeTask(int id);
    void completeAllTasks();

    void showRunningTasks();
    void showFinishedTasks();
    void menu();

private:
    std::vector<std::unique_ptr<Task>> scheduled;
    ThreadSafeQueue<std::shared_ptr<Task>> ready;
    std::vector<std::shared_ptr<Task>> running;
    std::mutex runningMutex;

    std::vector<std::shared_ptr<Task>> done;
    std::mutex doneMutex;

    std::vector<std::thread> workers;
    std::atomic<int> nextId;
    int workersCount;

    void startWorkers(int count);
    void workerLoop(int workerIndex);
    void shutdown();

    void printMenu();
    void handleAddTask();
    void handleCompleteTask();
};
