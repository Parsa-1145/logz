#include "logz/logger.hpp"
#include <X11/X.h>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

using namespace logz;
using namespace logz::core;

// ---------------------- CONSTANTS --------------------- //

const std::map<LogLevel, const char*> levelStrings{
    {ERROR, "[ERROR]"}, {INFO, "[INFO] "}, {DEBUG, "[DEBUG]"}, {WARNING, "[WARN] "}, {NONE, ""},
};
const std::map<LogLevel, const char*> ConsoleSink::levelColors = {
    {ERROR, "\033[31m"},
    {INFO, "\033[34m"},
    {DEBUG, "\033[33m"},
    {WARNING, "\033[38;5;208m"},
};

// ----------------------- UTILITY ---------------------- //

std::string getTimeString(std::chrono::system_clock::time_point now, TimeFormat timeFormat) {
    std::stringstream ss;

    if (timeFormat == SINCE_PROGRAM_START) {
        auto totalMicroseconds = std::chrono::duration_cast<std::chrono::microseconds>(now - LoggerManager::instance().startTime).count();

        long long minutes = totalMicroseconds / 60000000;
        long long seconds = (totalMicroseconds % 60000000) / 1000000;
        long long millis = (totalMicroseconds % 1000000) / 1000;
        long long micros = totalMicroseconds % 1000;

        ss << "[" << std::setw(2) << std::setfill('0') << minutes << ":" << std::setw(2) << std::setfill('0') << seconds << ":" << std::setw(3)
           << std::setfill('0') << millis << ":" << std::setw(3) << std::setfill('0') << micros << "]";
    } else {
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        ss << "[" << std::put_time(std::localtime(&now_time), "%Y-%m-%d %H:%M:%S") << "]";
    }

    return ss.str();
}

// ----------------------- MANAGER ---------------------- //

LoggerManager::LoggerManager() {
    running.store(true);
    ready.store(false);
    sinkThread = std::thread(&LoggerManager::sinkLoop, this);
    while (!ready.load()) {
    }
}
LoggerManager::~LoggerManager() {
    running.store(false);
    ready.store(false);
    sinkThread.join();
    while (!ready.load()) {
    }
}
LoggerManager& LoggerManager::instance() {
    static LoggerManager instance;
    return instance;
}
DefaultLogger& LoggerManager::createDefaultLogger(TimeFormat timeFormat, std::string name) {
    std::lock_guard<std::mutex> lock(loggersVectorMutex);
    loggers.push_back(std::move(std::unique_ptr<Logger>(new DefaultLogger(timeFormat, name))));
    return static_cast<DefaultLogger&>(*loggers.back());
}

FastLogger& LoggerManager::createFastLogger(std::string name) {
    std::lock_guard<std::mutex> lock(loggersVectorMutex);
    loggers.push_back(std::move(std::unique_ptr<Logger>(new FastLogger(name))));
    return static_cast<FastLogger&>(*loggers.back());
}

void core::LoggerManager::sinkLoop() {
    ready.store(true);

    Log log;
    while (running.load()) {
        std::lock_guard<std::mutex> lock(loggersVectorMutex);
        for (const auto& logger : loggers) {
            logger->sinkLogs();
        }
        std::this_thread::yield();
    }

    for (const auto& logger : loggers) {
        for (const auto& logger : loggers) {
            logger->sinkLogs();
        }
    }

    ready.store(true);
}

DefaultLogger& logz::createDefaultLogger(TimeFormat timeFormat, std::string name) {
    return LoggerManager::instance().createDefaultLogger(timeFormat, name);
}
FastLogger& logz::createFastLogger(std::string name) {
    return LoggerManager::instance().createFastLogger(name);
}

void DefaultLogger::sinkLogs() {
    core::Log log;
    while (logQueue->tryPop(log)) {
        auto timeString = getTimeString(log.timestamp, this->timeFormat);
        for (const auto& sink : sinks) {
            if (sink->logLevel >= log.level) {
                sink->log(log.message, this->name, timeString, log.level);
            }
        }
    }
}

void FastLogger::sinkLogs() {
    std::array<char, 128> log;
    while (logQueue->tryPop(log)) {
        for (const auto& sink : sinks) {
            sink->log(log.data());
        }
    }
}
// ----------------------- LOGGING ---------------------- //

bool DefaultLogger::warning(std::string str) {
    return log(LogLevel::WARNING, str);
}
bool DefaultLogger::info(std::string str) {
    return log(LogLevel::INFO, str);
}
bool DefaultLogger::error(std::string str) {
    return log(LogLevel::ERROR, str);
}
bool DefaultLogger::debug(std::string str) {
    return log(LogLevel::DEBUG, str);
}
bool DefaultLogger::log(LogLevel level, std::string msg) {
    return logQueue->push(Log{level, msg});
}
bool FastLogger::log(const char* msg) {
    if (!msg) return false;

    auto len = std::strlen(msg);
    if (len >= 128) return false;

    std::array<char, 128> buffer;
    std::strncpy(buffer.data(), msg, len);
    buffer[len] = '\0';

    return logQueue->push(buffer);
}
bool FastLogger::logInt(int num){
    std::array<char, 128> buffer;
    auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), num);
    *result.ptr = '\0';
    return logQueue->push(buffer);
}

// ------------------------ SINKS ----------------------- //

void Logger::addSink(std::unique_ptr<Sink> sink) {
    sinks.push_back(std::move(sink));
}
ConsoleSink& Logger::addConsoleSink(bool colored, LogLevel logLevel) {
    auto consoleSink = std::make_unique<ConsoleSink>(true, logLevel);
    addSink(std::move(consoleSink));
    return dynamic_cast<ConsoleSink&>(*sinks.back());
}
FileSink& Logger::addFileSink(std::string path, LogLevel logLevel) {
    auto fileSink = std::make_unique<FileSink>(path, logLevel);
    addSink(std::move(fileSink));
    return dynamic_cast<FileSink&>(*sinks.back());
}

Logger::~Logger() {
    for (const auto& sink : sinks) {
        sink->onClose();
    }
}

// -------- CONSOLE -------- //

void logz::ConsoleSink::log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) {
    if (colored) {
        std::cout << timeString << " " << levelColors.at(level) << levelStrings.at(level) << "\033[0m" << " [" << loggerName << "] " << message
                  << std::endl;
    } else {
        std::cout << timeString << " " << levelStrings.at(level) << " [" << loggerName << "] " << message << std::endl;
    }
}
void logz::ConsoleSink::log(const char* message) {
    std::cout << message << std::endl;
}

// --------- FILE --------- //

void logz::FileSink::log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) {
    file << timeString << " " << levelStrings.at(level) << " [" << loggerName << "] " << message << std::endl;
}
void logz::FileSink::log(const char* message) {
    file << message << std::endl;
}
void FileSink::onClose() {
    if (file.is_open()) {
        file.close();
    }
}
std::ofstream& FileSink::getFileStream(const std::string& path) {
    std::lock_guard<std::mutex> lock(fileRegistryMutex);

    auto it = fileRegistry.find(path);
    if (it != fileRegistry.end()) {
        return *(it->second);
    }

    auto [newIt, inserted] = fileRegistry.emplace(path, std::make_unique<std::ofstream>(path));

    return *(newIt->second);
}
