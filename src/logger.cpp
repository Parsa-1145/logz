#include "logger/logger.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>

using namespace logger;
using std::cout, std::endl;

Logger::Logger(LoggerCreateInfo createInfo){
    timeFormat = createInfo.timeFormat;
    startTime = std::chrono::high_resolution_clock::now();
}

// [mm:ss:uu:uu] [] TITLE:description
void Logger::log(LogLevel level, const char* msg, const char* group){
    logQueue.push(Log{level, group, msg});
}

void Logger::logsync(LogLevel level, const char* msg, const char* group){
    Log log = Log{level, group, msg};
    auto timeString = getTimeString(log.timestamp);
    for(const auto& sink : sinks){
        sink->log(log.message, log.group, timeString, levelStrings[log.level]);
    }
}

void Logger::sinkLoop(){
    cout<<"Loop started, is running: " << running << endl;

    ready.store(true, std::memory_order_release);
    while(running.load(std::memory_order_acquire)){
        Log log;
        logQueue.pop(log);

        auto timeString = getTimeString(log.timestamp);
        for(const auto& sink : sinks){
            sink->log(log.message, log.group, timeString, levelStrings[log.level]);
        }
    }

    flush(true);
    stopped.store(true, std::memory_order_release);
}
void Logger::flush(bool sink){
    while (true) {
        Log log;
        if(!logQueue.tryPop(log)) break;

        if(sink){
            auto timeString = getTimeString(log.timestamp);
            for(const auto& sink : sinks){
                sink->log(log.message, log.group, timeString, levelStrings[log.level]);
            }
        }
    }
}
std::string Logger::getTimeString(std::chrono::system_clock::time_point now){
    std::stringstream ss;

    if (timeFormat == SINCE_PROGRAM_START){
        auto totalMicroseconds = std::chrono::duration_cast<std::chrono::microseconds>(now - startTime).count();
    
        long long minutes = totalMicroseconds / 60000000;
        long long seconds = (totalMicroseconds % 60000000) / 1000000;
        long long millis = (totalMicroseconds % 1000000) / 1000;
        long long micros = totalMicroseconds % 1000;
    
        ss << "[" 
        << std::setw(2) << std::setfill('0') << minutes << ":" 
        << std::setw(2) << std::setfill('0') << seconds << ":" 
        << std::setw(3) << std::setfill('0') << millis << ":" 
        << std::setw(3) << std::setfill('0') << micros 
        << "]";
    }else{
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        ss << "[" << std::put_time(std::localtime(&now_time), "%Y-%m-%d %H:%M:%S") << "]";
    }

    return ss.str();
}

void Logger::addSink(std::unique_ptr<Sink> sink){
    sinks.push_back(std::move(sink));
}

void logger::FileSink::log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString){

}

void logger::ConsoleSink::log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString){
    // std::cout << timeString << " " << levelString << " " << group << message << std::endl;   
}

void Logger::warning(const char* str, const char* group) {
    log(LogLevel::WARNING, str, group);
}

void Logger::info(const char* str, const char* group) {
    log(LogLevel::INFO, str, group);
}

void Logger::error(const char* str, const char* group) {
    log(LogLevel::ERROR, str, group);
}

void Logger::debug(const char* str, const char* group) {
    log(LogLevel::DEBUG, str, group);
}

void Logger::start(){
    running.store(true, std::memory_order_release);
    ready.store(false, std::memory_order_release);
    stopped.store(false, std::memory_order_release);
    sinkThread = std::thread(&Logger::sinkLoop, this);
    cout << "Started the thread, is running: " << running << endl;
    while (!ready.load(std::memory_order_acquire)) {
    }
}

void Logger::stop(){
    running.store(false, std::memory_order_release);
    stopped.store(false, std::memory_order_release);
    // log(INFO, "Stopping the logger");
    cout << "Stopped the thread, is running: " << running << endl;
    while (!stopped.load(std::memory_order_acquire)) {
        logQueue.wake();
    }
    sinkThread.join();
}