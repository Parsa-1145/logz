#include "logz/logger.hpp"
#include <X11/X.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <map>
#include <mutex>
#include <string>
#include <thread>

using namespace logz;
using namespace logz::core;

// ----------------- CORE IMPLEMENTATION ---------------- //



// ---------------------- CONSTANTS --------------------- //

const std::map<LogLevel, const char*> levelStrings{
    {ERROR,   "[ERROR]"},
    {INFO,    "[INFO]"},
    {DEBUG,   "[DEBUG]"},
    {WARNING, "[WARN]"},
    {NONE,    ""},
};
const std::map<LogLevel, const char*> ConsoleSink::levelColors = {
    {ERROR,   "\033[41m"}, // red background
    {INFO,    "\033[44m"}, // blue background
    {DEBUG,   "\033[46m"}, // cyan background
    {WARNING, "\033[43m"}, // yellow background
};
// ----------------------- UTILITY ---------------------- //

std::string LoggerManager::getTimeString(std::chrono::system_clock::time_point now, TimeFormat timeFormat){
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

// ----------------------- MANAGER ---------------------- //

LoggerManager::LoggerManager(){
    running.store(true);
    ready.store(false);
    sinkThread = std::thread(&LoggerManager::sinkLoop, this);
    while (!ready.load()) {}
}
LoggerManager::~LoggerManager(){
    running.store(false);
    ready.store(false);
    sinkThread.join();
    while (!ready.load()) {}
}
LoggerManager& LoggerManager::instance() {
    static LoggerManager instance;
    return instance;
}
Logger& LoggerManager::createLogger(TimeFormat timeFormat, std::string name){
    std::lock_guard<std::mutex> lock(loggersVectorMutex);
    loggers.push_back(std::move(std::unique_ptr<Logger>(new Logger(timeFormat, name))));
    return *loggers.back();
}
void core::LoggerManager::sinkLoop(){
    ready.store(true);
    
    
    Log log;
    while(running.load()){
        std::lock_guard<std::mutex> lock(loggersVectorMutex);
        for(const auto& logger : loggers){
            if(!logger->logQueue.tryPop(log)){
                std::this_thread::yield();
            }else{
                auto timeString = getTimeString(log.timestamp, logger->timeFormat);
                for(const auto& sink : logger->sinks){
                    if(sink->logLevel > log.level){
                        sink->log(log.message, logger->name, timeString, log.level);
                    }
                }
            }
        }
    }

    for(const auto& logger : loggers){
        while (logger->logQueue.tryPop(log)){
            auto timeString = getTimeString(log.timestamp, logger->timeFormat);
            for(const auto& sink : logger->sinks){
                if(sink->logLevel > log.level){
                    sink->log(log.message, logger->name, timeString, log.level);
                }
            }
        }
    }

    ready.store(true);
}

Logger& logz::createLogger(TimeFormat timeFormat, std::string name){
    return LoggerManager::instance().createLogger(timeFormat, name);
}

// ----------------------- LOGGING ---------------------- //

bool Logger::warning(std::string str) {
    return log(LogLevel::WARNING, str);
}    
bool Logger::info(std::string str) {
    return log(LogLevel::INFO, str);
}    
bool Logger::error(std::string str) {
    return log(LogLevel::ERROR, str);
}    
bool Logger::debug(std::string str) {
    return log(LogLevel::DEBUG, str);
}    
bool Logger::log(LogLevel level, std::string msg){
    return logQueue.push(Log{level, msg});
}

// ------------------------ SINKS ----------------------- //

void Logger::addSink(std::unique_ptr<Sink> sink){
    sinks.push_back(std::move(sink));
}
ConsoleSink& Logger::addConsoleSink(bool colored, LogLevel logLevel){
    auto consoleSink = std::make_unique<ConsoleSink>(true, logLevel);
    addSink(std::move(consoleSink));
    return dynamic_cast<ConsoleSink&>(*sinks.back());
}
FileSink& Logger::addFileSink(std::string path, LogLevel logLevel){
    auto fileSink = std::make_unique<FileSink>(path, logLevel);
    addSink(std::move(fileSink));
    return dynamic_cast<FileSink&>(*sinks.back());
}

Logger::~Logger(){
    for(const auto& sink: sinks){
        sink->onClose();
    }
}

// -------- CONSOLE -------- //

void logz::ConsoleSink::log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level){
    if(colored){
        std::cout << timeString << " " << levelColors.at(level) << levelStrings.at(level) << "\033[0m" << " [" << loggerName << "] " << message << std::endl;   
    }else{
        std::cout << timeString << " " << levelStrings.at(level) << " [" << loggerName << "] " << message << std::endl;   
    }
}

// --------- FILE --------- //

void logz::FileSink::log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level){
    file << timeString << " " << levelStrings.at(level) << " [" << loggerName << "] "  << message << std::endl;   
}
void FileSink::onClose(){
    if(file.is_open()){
        file.close();
    }
}

std::ofstream& FileSink::getFileStream(const std::string& path) {
    std::lock_guard<std::mutex> lock(fileRegistryMutex);

    auto it = fileRegistry.find(path);
    if (it != fileRegistry.end()) {
        return *(it->second);
    }

    auto [newIt, inserted] = fileRegistry.emplace(
        path,
        std::make_unique<std::ofstream>(path)
    );

    return *(newIt->second);
}
