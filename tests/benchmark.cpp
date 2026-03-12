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
    Logger& log = createLogger(logz::SINCE_PROGRAM_START, "VUlKAN");

    ConsoleSink& consoleSink = log.addConsoleSink(true, LogLevel::DEBUG);
    FileSink& fileSink = log.addFileSink("log.txt", LogLevel::DEBUG);
    FileSink& fileSink2 = log.addFileSink("log2.txt", LogLevel::DEBUG);

    const int numRuns = 3000;

    ofstream csvFile("logging_benchmark.csv");
    csvFile << "run,async_time_ns,async_misses\n";

    auto chronoError = getChronoTime();

    cout<<chronoError<<endl;

    for (int run = 0; run < numRuns; run++) {
        unsigned int misses = 0;
        auto prevTime = chrono::high_resolution_clock::now();
        misses += !log.log(ERROR, "err");
        misses += !log.log(DEBUG, "debug");
        misses += !log.log(INFO, "info");
        misses += !log.log(WARNING, "warning");
        auto asyncTime = chrono::high_resolution_clock::now() - prevTime;
        

        float meanAsyncTimeNc = ((float) asyncTime.count()) / 4;
        csvFile << run << "," << meanAsyncTimeNc << "," << misses << "\n";
    }
    
    csvFile.close();
    return 0;
}