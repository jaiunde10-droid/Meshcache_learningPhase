
#include <iostream>
#include <thread>
#include <mutex>

int counter = 0;

std::mutex counterMutex;

void increment() {

    for (int i = 0; i < 100000; i++) {

        counterMutex.lock();
        counter++;
        counterMutex.unlock();
    }
}

int main() {

    std::thread t1(increment);
    std::thread t2(increment);

    t1.join();
    t2.join();
    std::cout << "Final counter: " << counter << "\n";

    return 0;
}
