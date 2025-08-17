
#include <iostream>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <string>
#include <cstring>


enum class Mode { Relaxed, AcqRel, SeqCst };

Mode parse_mode(int argc, char** argv) {
    Mode mode = Mode::SeqCst;
    if (argc >= 2) {
        std::string arg = argv[1];
        if (arg == "relaxed") mode = Mode::Relaxed;
        else if (arg == "acqrel") mode = Mode::AcqRel;
        else if (arg == "seqcst") mode = Mode::SeqCst;
        else {
            std::cerr << "Unknown mode \"" << arg
                << "\". Use: relaxed | acqrel | seqcst\n";
            std::exit(1);
        }
    }
    return mode;
}


struct Orders {
    std::memory_order load_order;
    std::memory_order store_order;
    std::memory_order rmw_order;  // для fetch_add/fetch_sub
};

Orders orders_for(Mode m) {
    switch (m) {
    case Mode::Relaxed:
        return { std::memory_order_relaxed,
                std::memory_order_relaxed,
                std::memory_order_relaxed };
    case Mode::AcqRel:
        // RMW — acq_rel, загрузки — acquire, записи-флаги — release
        return { std::memory_order_acquire,
                std::memory_order_release,
                std::memory_order_acq_rel };
    case Mode::SeqCst:
    default:
        return { std::memory_order_seq_cst,
                std::memory_order_seq_cst,
                std::memory_order_seq_cst };
    }
}

int main(int argc, char** argv) {
    Mode mode = parse_mode(argc, argv);
    Orders ord = orders_for(mode);

    const int maxClients = 10;


    std::atomic<int>  clientCount{ 0 };
    std::atomic<bool> clientsFinished{ false };


    std::mutex print_mtx;

    auto mode_name = [&]() {
        switch (mode) {
        case Mode::Relaxed: return "relaxed";
        case Mode::AcqRel:  return "acqrel";
        case Mode::SeqCst:  return "seqcst";
        }
        return "unknown";
        }();

        {
            std::lock_guard<std::mutex> lk(print_mtx);
            std::cout << "Launch. Mode memory_order: " << mode_name << "\n";
        }


        std::thread clientThread([&]() {
            for (int i = 0; i < maxClients; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                int prev = clientCount.fetch_add(1, ord.rmw_order) + 1;
                std::lock_guard<std::mutex> lk(print_mtx);
                std::cout << "[Client] A client has arrived. Total in the queue: " << prev << "\n";
            }

            clientsFinished.store(true, ord.store_order);
            {
                std::lock_guard<std::mutex> lk(print_mtx);
                std::cout << "[Client] The client intake has been completed\n";
            }
            });


        std::thread operatorThread([&]() {
            while (true) {
                bool served = false;

                int cnt = clientCount.load(ord.load_order);
                if (cnt > 0) {

                    clientCount.fetch_sub(1, ord.rmw_order);
                    {
                        std::lock_guard<std::mutex> lk(print_mtx);
                        int remain = clientCount.load(ord.load_order);
                        std::cout << "[Operator] Served the client. Remaining in the queue: " << remain << "\n";
                    }
                    served = true;
                }
                else {

                    bool finished = clientsFinished.load(ord.load_order);
                    if (finished && clientCount.load(ord.load_order) == 0) {

                        break;
                    }
                }

                if (served) {

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                }
                else {

                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }
            });

        clientThread.join();
        operatorThread.join();

        {
            std::lock_guard<std::mutex> lk(print_mtx);
            std::cout << "Queue processing completed\n";
        }
        return 0;
}
