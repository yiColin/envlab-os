#include <chrono>
#include <csignal>
#include <thread>
#include <iostream>
#include <cstdio>
#include <iomanip>
#include <unistd.h>
#include <cstring>
#include "temp/temperature_model.hpp"

namespace {
    volatile std::sig_atomic_t stop_requested = 0;

    void request_stop(int) {
        stop_requested = 1;
    }
}

int main(){
    struct sigaction action;
    memset(&action, 0, sizeof(action));

    action.sa_handler = request_stop;

    if(sigemptyset(&action.sa_mask) == -1 ||
        sigaction(SIGINT, &action, nullptr) == -1 ||
        sigaction(SIGTERM, &action, nullptr) == -1){
        std::perror("devsimd: install signal handler");
        return 1;
    }

    const auto pid = getpid();

    TemperatureModel model;

    unsigned long long sample = 0;
    std::cerr << "devsimd started pid =" << pid << std::endl;

    while(!stop_requested){
        model.step();
        std::cout << "pid = " << pid << "chamber = 1 sample = "<< sample ++
                    << "temperature = " << std::fixed << std::setprecision(2)
                    << model.current() << std::endl;

        if(!std::cout) {
            std::cerr << "devsimd: failed to write sample" << std::endl;
            return 1;
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cerr << "devsimd stopped pid=" << pid << std::endl;
    return 0;
}
