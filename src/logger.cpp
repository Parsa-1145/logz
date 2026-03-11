#include "logz/logger.hpp"
#include <X11/X.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <map>
#include <new>
#include <string>
#include <thread>

using namespace logz;

// ---------------------- CONSTANTS --------------------- //

const std::map<LogLevel, const char*> levelStrings{
    {ERROR,   "[ERROR]"},
    {INFO,    "[INFO] "},
    {DEBUG,   "[DEBUG]"},
    {WARNING, "[WARN] "},
    {NONE,    ""},
};
const std::map<LogLevel, const char*> ConsoleSink::levelColors = {
    {ERROR,   "\033[31m"},
    {INFO,    "\033[34m"},
    {DEBUG,   "\033[36m"},
    {WARNING, "\033[33m"},
};

// ----------------------- UTILITY ---------------------- //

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

// ----------------------- LOGGING ---------------------- //

bool Logger::warning(std::string str, std::string group) {
    return log(LogLevel::WARNING, str, group);
}
bool Logger::info(std::string str, std::string group) {
    return log(LogLevel::INFO, str, group);
}
bool Logger::error(std::string str, std::string group) {
    return log(LogLevel::ERROR, str, group);
}
bool Logger::debug(std::string str, std::string group) {
    return log(LogLevel::DEBUG, str, group);
}
bool Logger::log(LogLevel level, std::string msg, std::string group){
    return logQueue.push(Log{level, group, msg});
}
void Logger::logsync(LogLevel level, std::string msg, std::string group){
    auto timeString = getTimeString(std::chrono::high_resolution_clock::now());
    for(const auto& sink : sinks){
        if(sink->canSink(level, group)){
            sink->log(msg, group, timeString, level);
        }
    }
}

void Logger::sinkLoop(){
    ready.store(true);
    startTime = std::chrono::high_resolution_clock::now();
    
    Log log;
    while(running.load()){
        if(!logQueue.tryPop(log)){
            std::this_thread::yield();
        }else{
            auto timeString = getTimeString(log.timestamp);
            for(const auto& sink : sinks){
                if(sink->canSink(log.level, log.group)){
                    sink->log(log.message, log.group, timeString, log.level);
                }
            }
        }
    }

    while (true) {
        Log log;
        if(!logQueue.tryPop(log)) break;
    
        auto timeString = getTimeString(log.timestamp);
        for(const auto& sink : sinks){
            sink->log(log.message, log.group, timeString, log.level);
        }
    }
}

// ---------------------- THREADING --------------------- //

Logger::Logger(TimeFormat timeFormat): timeFormat(timeFormat){
    if(running.load()) return;

    running.store(true);
    ready.store(false);
    sinkThread = std::thread(&Logger::sinkLoop, this);
    while (!ready.load()) {}
}
Logger::~Logger(){
    if(running.load()) {
        running.store(false);
        
        sinkThread.join();
        for(const auto& sink: sinks){
            sink->onClose();
        }
    }
}
void Logger::stop(){
    if(!running.load()) return;
    running.store(false);
    
    sinkThread.join();
    for(const auto& sink: sinks){
        sink->onClose();
    }
}
void Logger::start(){
    if(running.load()) return;

    running.store(true);
    ready.store(false);
    sinkThread = std::thread(&Logger::sinkLoop, this);
    while (!ready.load()) {}
}

// ------------------------ SINKS ----------------------- //

void Logger::addSink(std::unique_ptr<Sink> sink){
    sinks.push_back(std::move(sink));
}

// ----------------------- CONSOLE ---------------------- //

void logz::ConsoleSink::log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){
    if(colored){
        std::cout << timeString << " " << levelColors.at(level) << levelStrings.at(level) << "\033[0m" << " " << group << message << std::endl;   
    }else{
        std::cout << timeString << " " << levelStrings.at(level) << " " << group << message << std::endl;   
    }
}

// ------------------------ FILE ------------------------ //

void logz::FileSink::log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){
    file << timeString << " " << levelStrings.at(level) << " " << group << message << std::endl;   
}
void FileSink::onClose(){
    file.close();
}