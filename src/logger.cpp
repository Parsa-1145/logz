#include "logger/logger.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

using namespace logger;
using std::cout, std::endl;

Logger::Logger(LoggerCreateInfo createInfo){
    timeFormat = createInfo.timeFormat;
    startTime = std::chrono::high_resolution_clock::now();
}

void FileSink::onClose(){
    // file.flush();
    file.close();
}

void FileSink::onStart(){
    if (append) {
        file = std::ofstream(path, std::ios::out | std::ios::app);
    } else {
        file = std::ofstream(path);
    }
}

bool Logger::log(LogLevel level, const char* msg, const char* group){
    return logQueue.push(Log{level, group, msg});
}

void Logger::logsync(LogLevel level, const char* msg, const char* group){
    auto timeString = getTimeString(std::chrono::high_resolution_clock::now());
    for(const auto& sink : sinks){
        sink->log(msg, group, timeString, levelStrings[level]);
    }
}

void Logger::sinkLoop(){
    ready.store(true, std::memory_order_release);
    Log log;
    while(running.load(std::memory_order_acquire)){
        if(!logQueue.tryPop(log)){
            std::this_thread::yield();
        }else{
            auto timeString = getTimeString(log.timestamp);
            for(const auto& sink : sinks){
                sink->log(log.message, log.group, timeString, levelStrings[log.level]);
            }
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
    file << timeString << " " << levelString << " " << group << message << std::endl;   
}

void logger::ConsoleSink::log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString){
    std::cout << timeString << " " << levelString << " " << group << message << std::endl;   
}

bool Logger::warning(const char* str, const char* group) {
    return log(LogLevel::WARNING, str, group);
}

bool Logger::info(const char* str, const char* group) {
    return log(LogLevel::INFO, str, group);
}

bool Logger::error(const char* str, const char* group) {
    return log(LogLevel::ERROR, str, group);
}

bool Logger::debug(const char* str, const char* group) {
    return log(LogLevel::DEBUG, str, group);
}

void Logger::start(){
    running.store(true, std::memory_order_release);
    ready.store(false, std::memory_order_release);
    stopped.store(false, std::memory_order_release);
    for(const auto& sink: sinks){
        sink->onStart();
    }
    sinkThread = std::thread(&Logger::sinkLoop, this);
    while (!ready.load(std::memory_order_acquire)) {
    }
}

void Logger::stop(){
    running.store(false, std::memory_order_release);
    stopped.store(false, std::memory_order_release);
    while (!stopped.load(std::memory_order_acquire)) {
    }
    sinkThread.join();
    
    for(const auto& sink: sinks){
        sink->onClose();
    }
}