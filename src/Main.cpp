#include "TaskManager.hpp"
#include <iostream>

int main() {
    std::cout << "Task Manager demo\n";
    TaskManager tm(4);

    tm.addTask("A", 1500);
    tm.addTask("B", 1000);
    tm.addTask("C", 2000);
    tm.addTask("D", 2500);
    tm.addTask("E", 3000);
    tm.addTask("F", 4000);

    tm.menu();

    std::cout << "Program exiting cleanly.\n";
    return 0;
}
