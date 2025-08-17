#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>

using namespace std;

class Data {
public:
    explicit Data(int value) : value(value) {}
    int getValue() const { return value; }
    void setValue(int v) { value = v; }
    mutable mutex mtx;

    friend void swap_with_lock(Data& a, Data& b);
    friend void swap_with_scoped_lock(Data& a, Data& b);
    friend void swap_with_unique_lock(Data& a, Data& b);

private:
    int value;
};

// Вариант 1: std::lock
void swap_with_lock(Data& a, Data& b) {
    if (&a == &b) return;
    lock(a.mtx, b.mtx);
    lock_guard<mutex> lockA(a.mtx, adopt_lock);
    lock_guard<mutex> lockB(b.mtx, adopt_lock);
    std::swap(a.value, b.value);
}

// Вариант 2: std::scoped_lock
void swap_with_scoped_lock(Data& a, Data& b) {
    if (&a == &b) return;
    scoped_lock lock(a.mtx, b.mtx);
    std::swap(a.value, b.value);
}

// Вариант 3: std::unique_lock
void swap_with_unique_lock(Data& a, Data& b) {
    if (&a == &b) return;
    unique_lock<mutex> lockA(a.mtx, defer_lock);
    unique_lock<mutex> lockB(b.mtx, defer_lock);
    lock(lockA, lockB);
    std::swap(a.value, b.value);
}

int main() {
    Data d1(10);
    Data d2(20);

    cout << "Before exchange: d1=" << d1.getValue() << ", d2=" << d2.getValue() << "\n";

    swap_with_lock(d1, d2);
    cout << "After swap_with_lock: d1=" << d1.getValue() << ", d2=" << d2.getValue() << "\n";

    swap_with_scoped_lock(d1, d2);
    cout << "After swap_with_scoped_lock: d1=" << d1.getValue() << ", d2=" << d2.getValue() << "\n";

    swap_with_unique_lock(d1, d2);
    cout << "After swap_with_unique_lock: d1=" << d1.getValue() << ", d2=" << d2.getValue() << "\n";

    return 0;
}
