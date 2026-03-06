#include "iostream"
#include "logger/logger.hpp"
#include <chrono>
#include <format>
#include <memory>

int main(){
    logger::LoggerCreateInfo createInfo = {};
    createInfo.timeFormat = logger::TimeFormat::SINCE_PROGRAM_START;

    logger::Logger log(createInfo);
    log.addSink(std::make_unique<logger::ConsoleSink>());

    log.start();
    
    int test = 10000;

    auto prevTime = std::chrono::high_resolution_clock::now();
    for (int i; i < test; i++) {
        log.log(logger::WARNING,"test");
        log.log(logger::WARNING,"test");
        log.log(logger::WARNING,"test");
        log.log(logger::WARNING,"test");
    }
    auto curTime = std::chrono::high_resolution_clock::now();

    auto asyncTime = curTime - prevTime;
    log.stop();
    
    log.start();
    prevTime = std::chrono::high_resolution_clock::now();
    for (int i; i < test; i++) {
        log.logsync(logger::WARNING, "test");
        log.logsync(logger::WARNING, "test");
        log.logsync(logger::WARNING, "test");
        log.logsync(logger::WARNING, "test");
    }
    curTime = std::chrono::high_resolution_clock::now();
    auto syncTime = curTime - prevTime;
    std::cout << "Async logging time: " << asyncTime << std::endl;
    std::cout << "Sync logging time: " << syncTime << std::endl;
    log.stop();

    return 0;
}