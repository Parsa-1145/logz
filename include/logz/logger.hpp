#pragma once

#include <atomic>
#include <chrono>
#include <fstream>
#include <map>
#include <memory>
#include <vector>
#include <thread>
#include "logz/concurrent_queue.hpp"

namespace logz {
    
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

    // ------------------------ SINKS ----------------------- //

    class Sink{
        friend class Logger;
        
        public:
            Sink(std::vector<std::string> allowedGroups, LogLevel logLevel):allowedGroups(allowedGroups), logLevel(logLevel){};
            ~Sink() = default;

            void setLogLevel(LogLevel logLevel){this->logLevel=logLevel;}
            void setAllowedGroups(std::vector<std::string> allowedGroups){this->allowedGroups = std::move(allowedGroups);}
    
        protected:
            LogLevel logLevel;
            std::vector<std::string> allowedGroups;

            virtual void onClose(){};
            virtual void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level){};

            bool canSink(LogLevel level,std::string& group){
                if(level > logLevel) return false;
                if (allowedGroups.empty() || group.empty()) return true;
                for (const auto& g: allowedGroups){
                    if (g.compare(group)) return true;
                }
                return false;
            }
    };
    
    class ConsoleSink: public Sink{
        public:
            ConsoleSink(bool colored, std::vector<std::string> allowedGroups, LogLevel logLevel)
            : Sink(allowedGroups, logLevel), colored(colored) {}
            
            void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level) override;

            void setColored(){}
        private:
            bool colored;
            static const std::map<LogLevel, const char*> levelColors;
    };
    
    class FileSink: public Sink{
        public:
            FileSink(std::string path, std::vector<std::string> allowedGroups, LogLevel logLevel)
            : Sink(allowedGroups, logLevel), path(path) {
                file = std::ofstream(path);
            }
            
            void onClose() override;
        
        private:
            void log(const std::string& message, const std::string& group, const std::string& timeString, LogLevel level) override;
            std::ofstream file;
            std::string path;
    };

    // ----------------------- LOGGER ----------------------- //

    class Logger{
    public:
        Logger(TimeFormat timeFormat = SINCE_PROGRAM_START): timeFormat(timeFormat){}

        void addSink(std::unique_ptr<Sink> sink);
  
        void start();
        void stop();
        
        bool log(LogLevel level, std::string str, std::string group="");

        bool warning(std::string str, std::string group="");
        bool info   (std::string str, std::string group="");
        bool error  (std::string str, std::string group="");
        bool debug  (std::string str, std::string group="");
        
        void logsync(LogLevel level, std::string str, std::string group="");

    private:
        std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
        TimeFormat timeFormat;
        ConcurrentQueue<Log, 11000> logQueue;

        std::vector<std::unique_ptr<Sink>> sinks;
        
        std::thread sinkThread;
        std::atomic<bool> running = (false);
        std::atomic<bool> ready = (false);

        void sinkLoop();
        std::string getTimeString(std::chrono::system_clock::time_point now);
    };
}

namespace logzStatic {
    static logz::Logger logger;

    static bool log     (logz::LogLevel level, std::string str, std::string group=""){return logger.log(level, str, group);}

    static bool warning (std::string str, std::string group=""){return logger.warning (str, group);}
    static bool info    (std::string str, std::string group=""){return logger.info    (str, group);}
    static bool error   (std::string str, std::string group=""){return logger.error   (str, group);}
    static bool debug   (std::string str, std::string group=""){return logger.debug   (str, group);}

    static void start(){logger.start();}
    static void stop(){logger.stop();}

    static void addSink(std::unique_ptr<logz::Sink> sink){logger.addSink(std::move(sink));}
}