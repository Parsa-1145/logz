#include "logz/logger.hpp"
#include <chrono>
#include <fstream>
#include <iostream>

using namespace logz;
using namespace std;

int getChronoTime(int runs = 1000) {
    float total = 0;
    for (int run = 0; run < runs; run++) {
        auto prevTime = chrono::high_resolution_clock::now();
        auto asyncTime = chrono::high_resolution_clock::now() - prevTime;

        total += asyncTime.count();
    }

    return total / runs;
}

int main() {
    DefaultLogger& log = createDefaultLogger(logz::SINCE_PROGRAM_START, "VUlKAN");
    FastLogger& logFast = createFastLogger("VUlKAN2");

    log.addConsoleSink(true, LogLevel::DEBUG);
    log.addFileSink("log.txt", LogLevel::DEBUG);
    log.addFileSink("log2.txt", LogLevel::DEBUG);

    logFast.addConsoleSink(true, LogLevel::DEBUG);
    logFast.addFileSink("logFast.txt", LogLevel::DEBUG);
    logFast.addFileSink("logFast2.txt", LogLevel::DEBUG);

    const int numRuns = 10000;

    ofstream csvFile("logging_benchmark.csv");
    csvFile << "run,default_logger_time,fast_logger_time,chunk_allocations\n";

    auto chronoError = getChronoTime();

    cout << chronoError << endl;

    for (int run = 0; run < numRuns; run++) {
        unsigned int chunkAllocations = 0;


        auto prevTime = chrono::high_resolution_clock::now();
        char buffer[32];
        std::to_chars(buffer, buffer + sizeof(buffer), run);
        chunkAllocations += log.log(WARNING, buffer);
        auto defaultTime = chrono::high_resolution_clock::now() - prevTime;

        prevTime = chrono::high_resolution_clock::now();
        char buffer2[32];
        std::to_chars(buffer2, buffer2 + sizeof(buffer2), run);
        chunkAllocations += logFast.log(buffer);
        auto fastTime = chrono::high_resolution_clock::now() - prevTime;

        float meanDefaultTimeNs = ((float)defaultTime.count());
        float meanFastTimeNs = ((float)fastTime.count());
        csvFile << run << "," << meanDefaultTimeNs << "," << meanFastTimeNs << "," << chunkAllocations << "\n";
    }

    csvFile.close();
    return 0;
}