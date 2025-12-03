#include "TaskManager.hpp"
#include <iostream>
#include <algorithm>
#include <limits>
#include <chrono>
#include <thread>

TaskManager::TaskManager(int workerCount)
    : nextId(1), workersCount(workerCount)
{
    startWorkers(workerCount);
}

TaskManager::~TaskManager() {
    shutdown();
}

void TaskManager::addTask(const std::string& title, int duration_ms) {
    auto t = std::make_unique<Task>(nextId++, title, duration_ms);
    scheduled.push_back(std::move(t));
    std::cout << "Task added with id=" << nextId - 1 << "\n";
}

void TaskManager::completeTask(int id) {
    auto it = std::find_if(scheduled.begin(), scheduled.end(),
        [id](const std::unique_ptr<Task>& p) { return p && p->id == id; });

    if (it == scheduled.end()) {
        std::cout << "No scheduled task with id=" << id << "\n";
        return;
    }

    std::shared_ptr<Task> sp(std::move(*it));
    scheduled.erase(it);
    ready.push(sp);
    std::cout << "Task " << id << " dispatched to ready queue.\n";
}

void TaskManager::completeAllTasks() {
    for (auto& up : scheduled) {
        if (up) ready.push(std::shared_ptr<Task>(std::move(up)));
    }
    scheduled.clear();
    std::cout << "All scheduled tasks dispatched.\n";
}

void TaskManager::showRunningTasks() {
    std::lock_guard<std::mutex> lk(runningMutex);
    if (running.empty()) { std::cout << "No tasks currently running.\n"; return; }
    std::cout << "Running tasks:\n";
    for (const auto& sp : running) {
        if (sp)
            std::cout << "  id=" << sp->id << " title=\"" << sp->title
                      << "\" duration_ms=" << sp->duration_ms
                      << " finished=" << sp->finished.load() << "\n";
    }
}

void TaskManager::showFinishedTasks() {
    std::lock_guard<std::mutex> lk(doneMutex);
    if (done.empty()) { std::cout << "No finished tasks.\n"; return; }
    std::cout << "Finished tasks:\n";
    for (const auto& sp : done) {
        if (sp)
            std::cout << "  id=" << sp->id << " title=\"" << sp->title
                      << "\" duration_ms=" << sp->duration_ms << "\n";
    }
}

void TaskManager::menu() {
    bool runningMenu = true;
    while (runningMenu) {
        printMenu();
        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::string rest; std::getline(std::cin, rest);
            continue;
        }
        switch (choice) {
            case 1: handleAddTask(); break;
            case 2: handleCompleteTask(); break;
            case 3: completeAllTasks(); break;
            case 4: showRunningTasks(); break;
            case 5: showFinishedTasks(); break;
            case 6: runningMenu = false; shutdown(); break;
            default: std::cout << "Unknown option.\n";
        }
    }
    std::cout << "Exiting menu.\n";
}

void TaskManager::startWorkers(int count) {
    for (int i = 0; i < count; ++i) {
        workers.emplace_back([this, i]() { workerLoop(i); });
    }
}

void TaskManager::workerLoop(int workerIndex) {
    while (true) {
        auto task = ready.pop();
        if (!task) break;

        {
            std::lock_guard<std::mutex> lk(runningMutex);
            running.push_back(task);
        }

        std::cout << "[worker " << workerIndex << "] started task id=" << task->id
                  << " title=\"" << task->title << "\"\n";

        std::this_thread::sleep_for(std::chrono::milliseconds(task->duration_ms));
        task->finished.store(true);

        {
            std::lock_guard<std::mutex> lk(runningMutex);
            auto it = std::find_if(running.begin(), running.end(),
                [&task](const std::shared_ptr<Task>& p){ return p && p->id==task->id; });
            if (it != running.end()) running.erase(it);
        }

        {
            std::lock_guard<std::mutex> lk(doneMutex);
            done.push_back(task);
        }

        std::cout << "[worker " << workerIndex << "] finished task id=" << task->id << "\n";
    }
}

void TaskManager::shutdown() {
    ready.shutdown();
    for (auto& t : workers)
        if (t.joinable()) t.join();
    workers.clear();
}

void TaskManager::printMenu() {
    std::cout << "\n-- TaskManager Menu --\n"
              << "1) addTask\n"
              << "2) completeTask(id)\n"
              << "3) completeAllTasks\n"
              << "4) showRunningTasks\n"
              << "5) showFinishedTasks\n"
              << "6) exit\n"
              << "Choose an option: ";
}

void TaskManager::handleAddTask() {
    std::string title;
    int duration;
    std::cout << "Enter title (single line): ";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, title);
    std::cout << "Enter duration in ms: ";
    while (!(std::cin >> duration)) {
        std::cin.clear();
        std::string junk; std::getline(std::cin, junk);
        std::cout << "Invalid duration. Enter an integer: ";
    }
    addTask(title, duration);
}

void TaskManager::handleCompleteTask() {
    int id;
    std::cout << "Enter task id to complete: ";
    if (!(std::cin >> id)) {
        std::cin.clear();
        std::string junk; std::getline(std::cin, junk);
        std::cout << "Invalid id.\n";
        return;
    }
    completeTask(id);
}
