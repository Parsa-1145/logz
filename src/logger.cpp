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
Logger& LoggerManager::createLogger(TimeFormat timeFormat){
    std::lock_guard<std::mutex> lock(loggersVectorMutex);
    loggers.push_back(std::move(Logger::create(timeFormat)));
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
                    if(sink->canSink(log.level, log.group)){
                        sink->log(log.message, log.group, timeString, log.level);
                    }
                }
            }
        }
    }

    for(const auto& logger : loggers){
        while (logger->logQueue.tryPop(log)){
            auto timeString = getTimeString(log.timestamp, logger->timeFormat);
            for(const auto& sink : logger->sinks){
                if(sink->canSink(log.level, log.group)){
                    sink->log(log.message, log.group, timeString, log.level);
                }
            }
        }
    }

    ready.store(true);
}

Logger& logz::createLogger(TimeFormat timeFormat){
    return LoggerManager::instance().createLogger(timeFormat);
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

// ------------------------ SINKS ----------------------- //

void Logger::addSink(std::unique_ptr<Sink> sink){
    sinks.push_back(std::move(sink));
}
ConsoleSink& Logger::addConsoleSink(bool colored, std::vector<std::string> allowedGroups, LogLevel logLevel){
    auto consoleSink = std::make_unique<ConsoleSink>(true, allowedGroups, logLevel);
    addSink(std::move(consoleSink));
    return dynamic_cast<ConsoleSink&>(*sinks.back());
}
FileSink& Logger::addFileSink(std::string path, std::vector<std::string> allowedGroups, LogLevel logLevel){
    auto fileSink = std::make_unique<FileSink>(path, allowedGroups, logLevel);
    addSink(std::move(fileSink));
    return dynamic_cast<FileSink&>(*sinks.back());
}

Logger::~Logger(){
    for(const auto& sink: sinks){
        sink->onClose();
    }
}

// -------- CONSOLE -------- //

void logz::ConsoleSink::log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){
    if(colored){
        std::cout << timeString << " " << levelColors.at(level) << levelStrings.at(level) << "\033[0m" << " " << group << " - " << message << std::endl;   
    }else{
        std::cout << timeString << " " << levelStrings.at(level) << " " << group << " - " << message << std::endl;   
    }
}

// --------- FILE --------- //

void logz::FileSink::log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){
    file << timeString << " " << levelStrings.at(level) << " " << group << " - "  << message << std::endl;   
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
