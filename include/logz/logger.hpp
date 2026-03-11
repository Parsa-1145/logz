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
            std::string group;
            LogLevel level;
            std::chrono::system_clock::time_point timestamp;
    
            Log() {}
            Log(LogLevel lvl, std::string grp, std::string msg)
            : level(lvl), group(std::move(grp)), message(std::move(msg)), 
            timestamp(std::chrono::system_clock::now()) {}
        };
    }

    // ------------------------ SINKS ----------------------- //

    class Sink{
        friend class core::LoggerManager;
        friend class Logger;
        
        public:
            void setAllowedGroups(std::vector<std::string> allowedGroups){this->allowedGroups = std::move(allowedGroups);}
            void setLogLevel(LogLevel logLevel){this->logLevel=logLevel;}
        
        protected:
        
            LogLevel logLevel;
            std::vector<std::string> allowedGroups;
        
            Sink(std::vector<std::string> allowedGroups, LogLevel logLevel):allowedGroups(allowedGroups), logLevel(logLevel){std::cout<<"asdasd"<<std::endl;};
            virtual void onClose(){};
            virtual void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){};

            bool canSink(LogLevel level,std::string& group){
                if(level > logLevel) return false;
                if (allowedGroups.empty() || group.empty()) return true;
                for (const auto& g: allowedGroups){
                    if (!g.compare(group)) return true;
                }
                return false;
            }
    };
    
    class ConsoleSink: public Sink{
        public:
            void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level) override;
            ConsoleSink(bool colored, std::vector<std::string> allowedGroups, LogLevel logLevel)
            : Sink(allowedGroups, logLevel), colored(colored) {}
        
        private:

            bool colored;
            static const std::map<LogLevel, const char*> levelColors;
    };
    
    class FileSink: public Sink{
        public:
            FileSink(std::string path, std::vector<std::string> allowedGroups, LogLevel logLevel)
            : Sink(allowedGroups, logLevel), path(path), file(getFileStream(path)) {}
            void onClose() override;

        private:
            void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level) override;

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
        ConsoleSink& addConsoleSink(bool colored, std::vector<std::string> allowedGroups, LogLevel logLevel);
        FileSink& addFileSink(std::string path, std::vector<std::string> allowedGroups, LogLevel logLevel);
        
        bool log(LogLevel level, std::string str, std::string group="");
        
        bool warning(std::string str, std::string group="");
        bool info   (std::string str, std::string group="");
        bool error  (std::string str, std::string group="");
        bool debug  (std::string str, std::string group="");

    private:
        friend class core::LoggerManager;
    
        Logger(TimeFormat timeFormat = SINCE_PROGRAM_START):timeFormat(timeFormat){};
        static std::unique_ptr<Logger> create(TimeFormat fmt) {
            return std::unique_ptr<Logger>(new Logger(fmt));
        }
        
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
            
            Logger& createLogger(TimeFormat timeFormat);
            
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

    Logger& createLogger(TimeFormat timeFormat);
}