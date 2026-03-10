#include <iostream>
#include <fstream>
#include <chrono>
#include "logz/logger.hpp"

using namespace logz;
using namespace std;

int getChronoTime(int runs = 1000){
    float total = 0;
    for (int run = 0; run < runs; run++){
        auto prevTime = chrono::high_resolution_clock::now();
        auto asyncTime = chrono::high_resolution_clock::now() - prevTime;

        total += asyncTime.count();
    }

    return total / runs;
}

int main() {
    Logger log(TimeFormat::SINCE_PROGRAM_START);

    auto consoleSink = make_unique<ConsoleSink>(true, vector<string>{}, LogLevel::INFO);
    auto fileSink = make_unique<FileSink>("log.txt", vector<string>{}, LogLevel::DEBUG);
    auto fileSink2 = make_unique<FileSink>("log2.txt", vector<string>{}, LogLevel::DEBUG);

    log.addSink(std::move(consoleSink));
    log.addSink(std::move(fileSink));
    log.addSink(std::move(fileSink2));
    
    const int numRuns = 100;
    const int testIterations = 10000;

    ofstream csvFile("logging_benchmark.csv");
    csvFile << "run,async_time_ns,sync_time_ns,async_misses\n";

    auto chronoError = getChronoTime();

    cout<<chronoError<<endl;

    for (int run = 0; run < numRuns; run++) {
        log.start();
        unsigned int misses = 0;
        auto prevTime = chrono::high_resolution_clock::now();
        for (int i = 0; i < testIterations; i++) {
            misses += !log.log(ERROR, "async");
        }
        auto asyncTime = chrono::high_resolution_clock::now() - prevTime;
        log.stop();
        log.start();
        prevTime = chrono::high_resolution_clock::now();
        for (int i = 0; i < testIterations; i++) {
            log.logsync(WARNING, "sync");
        }
        auto syncTime = chrono::high_resolution_clock::now() - prevTime;
        log.stop();

        float meanAsyncTimeNc = (((float) asyncTime.count()) / (testIterations - misses)) - chronoError;
        float meanSyncTimeNc = (((float) syncTime.count()) / testIterations) - chronoError;

        csvFile << run << "," << meanAsyncTimeNc << "," << meanSyncTimeNc << "," << misses << "\n";
    }
    
    csvFile.close();
    return 0;
}