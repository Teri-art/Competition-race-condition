#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <iomanip>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

mutex print_mtx;

void move_cursor(int row, int col) {
    cout << "\033[" << row << ";" << col << "H";
}

void clear_screen() {
    cout << "\033[2J\033[H";
}

void worker(int index, int bar_length) {
    auto start_time = chrono::steady_clock::now();
    auto thread_id = this_thread::get_id();

    for (int i = 0; i <= bar_length; ++i) {
        {
            lock_guard<mutex> lock(print_mtx);
            move_cursor(index + 1, 1);
            cout << "Flow #" << setw(2) << index + 1
                << " | ID: " << thread_id << " | [";
            for (int j = 0; j < bar_length; ++j) {
                cout << (j < i ? "#" : " ");
            }
            cout << "]";
            cout.flush();
        }
        this_thread::sleep_for(chrono::milliseconds(100 + (rand() % 200)));
    }

    auto end_time = chrono::steady_clock::now();
    chrono::duration<double> elapsed = end_time - start_time;

    {
        lock_guard<mutex> lock(print_mtx);
        move_cursor(index + 1, 1);
        cout << "Flow #" << setw(2) << index + 1
            << " | ID: " << thread_id
            << " | Completed in " << fixed << setprecision(2)
            << elapsed.count() << " s";
        cout.flush();
    }
}

int main() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

    const int num_threads = 5;
    const int bar_length = 30;

    clear_screen();
    cout.flush();

    thread threads[num_threads];

    for (int i = 0; i < num_threads; ++i) {
        threads[i] = thread(worker, i, bar_length);
    }

    for (int i = 0; i < num_threads; ++i) {
        threads[i].join();
    }

    move_cursor(num_threads + 2, 1);
    cout << "All streams are complete\n";
}
