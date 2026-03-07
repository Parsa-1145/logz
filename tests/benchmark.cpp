#include <iostream>
#include <fstream>
#include <chrono>
#include "logger/logger.hpp"

int main() {
    logger::LoggerCreateInfo createInfo = {};
    createInfo.timeFormat = logger::TimeFormat::SINCE_PROGRAM_START;
    logger::Logger log(createInfo);
    log.addSink(std::make_unique<logger::ConsoleSink>());
    log.addSink(std::make_unique<logger::FileSink>("test.txt", true));
    log.addSink(std::make_unique<logger::FileSink>("test2.txt", true));
    
    const int numRuns = 100;
    const int testIterations = 10000;

    std::ofstream csvFile("logging_benchmark.csv");
    csvFile << "run,async_time_ns,sync_time_ns, async_misses\n";
    for (int run = 0; run < numRuns; run++) {
        log.start();
        unsigned int misses = 0;
        auto prevTime = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < testIterations; i++) {
            misses += !log.log(logger::WARNING, "async");
        }
        auto asyncTime = std::chrono::high_resolution_clock::now() - prevTime;
        log.stop();
        log.start();
        prevTime = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < testIterations; i++) {
            log.logsync(logger::WARNING, "sync");
        }
        auto syncTime = std::chrono::high_resolution_clock::now() - prevTime;
        log.stop();

        float meanAsyncTimeNc = ((float) asyncTime.count()) / (testIterations - misses);
        float meanSyncTimeNc = ((float) syncTime.count()) / testIterations;

        csvFile << run << "," << meanAsyncTimeNc << "," << meanSyncTimeNc << "," << misses << "\n";
    }
    

    csvFile.close();
    return 0;
}