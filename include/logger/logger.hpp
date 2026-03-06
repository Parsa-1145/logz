#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <vector>
#include "concurrentQueue.hpp"

namespace logger {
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

    struct LoggerCreateInfo{
        TimeFormat timeFormat = SINCE_PROGRAM_START;
    };
    
    class Sink{
        public:
            ~Sink() = default;
            virtual void log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString){};
    };

    struct Log{
        std::string message;
        std::string group;
        LogLevel level;
        std::chrono::system_clock::time_point timestamp;

        Log() {}
        Log(LogLevel lvl, std::string grp, std::string msg)
        : level(lvl), group(std::move(grp)), message(std::move(msg)), 
          timestamp(std::chrono::system_clock::now()) {}
    };
    
    class Logger{
        public:
            Logger(LoggerCreateInfo createInfo);

            void addSink(std::unique_ptr<Sink> sink);

            void start();
            void stop();
            void flush(bool sink=false);
        
            void log(LogLevel level, const char* str, const char* group="");
            void warning(const char* str, const char* group="");
            void info   (const char* str, const char* group="");
            void error  (const char* str, const char* group="");
            void debug  (const char* str, const char* group="");

            void logsync(LogLevel level, const char* str, const char* group="");
        private:
            std::map<LogLevel, const char*> levelStrings{
                {ERROR,   "[ERROR]"},
                {INFO,    "[INFO] "},
                {DEBUG,   "[DEBUG]"},
                {WARNING, "[WARN] "},
            };

            ConcurrentQueue<Log> logQueue;
            std::string getTimeString(std::chrono::system_clock::time_point now);

            std::vector<std::unique_ptr<Sink>> sinks;
            std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
            TimeFormat timeFormat;
            
            void sinkLoop();
            std::thread sinkThread;
            std::atomic<bool> running = (false);
            std::atomic<bool> ready = (false);
            std::atomic<bool> stopped = (false);
    };
    
    class ConsoleSink: public Sink{
        public:
            void log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString) override;
    };
    
    class FileSink: public Sink{
        public:
            void log(const std::string& message, const std::string& group, const std::string& timeString, const std::string& levelString) override;
            FileSink(const char* path);
    };
}