#pragma once

#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <thread>
#include "logz/concurrent_queue.hpp"


namespace logz {
    namespace core {
        class LoggerManager;
    }
    
    // ------------------------ ENUMS ----------------------- //
    
    enum LogLevel{
        NONE,
        ERROR,
        INFO,
        WARNING,
        DEBUG
    };

    enum TimeFormat{
        SINCE_PROGRAM_START,
        TIME_AND_DATE
    };
    
    // ----------------------- STRUCTS ---------------------- //

    namespace core {
        struct Log{
            std::string message;
            LogLevel level;
            std::chrono::system_clock::time_point timestamp;
    
            Log() {}
            Log(LogLevel lvl, std::string msg)
            : level(lvl), message(std::move(msg)), 
            timestamp(std::chrono::system_clock::now()) {}
        };
    }

    // ------------------------ SINKS ----------------------- //

    class Sink{
        friend class core::LoggerManager;
        friend class Logger;
        
        public:
            void setLogLevel(LogLevel logLevel){this->logLevel=logLevel;}
        
        protected:
        
            LogLevel logLevel;
        
            Sink(LogLevel logLevel): logLevel(logLevel){};
            virtual void onClose(){};
            virtual void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level){};
    };
    
    class ConsoleSink: public Sink{
        public:
            void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) override;
            ConsoleSink(bool colored, LogLevel logLevel)
            : Sink(logLevel), colored(colored) {}
        
        private:

            bool colored;
            static const std::map<LogLevel, const char*> levelColors;
    };
    
    class FileSink: public Sink{
        public:
            FileSink(std::string path, LogLevel logLevel)
            : Sink(logLevel), path(path), file(getFileStream(path)) {}
            void onClose() override;

        private:
            void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) override;

            inline static std::map<std::string, std::unique_ptr<std::ofstream>> fileRegistry{};
            inline static std::mutex fileRegistryMutex{};
            static std::ofstream& getFileStream(const std::string& path);

            std::ofstream& file;
            std::string path;
    };

    // ----------------------- LOGGER ----------------------- //

    class Logger{
    public:
        ~Logger();
        
        void addSink(std::unique_ptr<Sink> sink);
        ConsoleSink& addConsoleSink(bool colored, LogLevel logLevel);
        FileSink& addFileSink(std::string path, LogLevel logLevel);
        
        bool log(LogLevel level, std::string str);
        
        bool warning(std::string str);
        bool info   (std::string str);
        bool error  (std::string str);
        bool debug  (std::string str);
    private:
        friend class core::LoggerManager;

        const std::string name;
    
        Logger(TimeFormat timeFormat, std::string name):timeFormat(timeFormat), name(name){};
        
        TimeFormat timeFormat;
        ConcurrentQueue<core::Log, 10000> logQueue;
        
        std::vector<std::unique_ptr<Sink>> sinks;
    };
    
    namespace core {
        class LoggerManager{
        public:
            
            static LoggerManager& instance();
            std::string getTimeString(std::chrono::system_clock::time_point now, TimeFormat timeFormat);
            const std::chrono::time_point<std::chrono::high_resolution_clock> startTime = std::chrono::high_resolution_clock::now();
            
            Logger& createLogger(TimeFormat timeFormat, std::string name);
            
        private:        
            std::vector<std::unique_ptr<Logger>> loggers;    
            std::mutex loggersVectorMutex;
            std::atomic<bool> running = (false);
            std::atomic<bool> ready = (false);
            
            std::thread sinkThread;
        
            LoggerManager();
            ~LoggerManager();
            void sinkLoop();
        };
    };

    Logger& createLogger(TimeFormat timeFormat, std::string name);
}