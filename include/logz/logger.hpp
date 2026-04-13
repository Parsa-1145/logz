#pragma once

#include "logz/concurrent_queue.hpp"
#include <atomic>
#include <chrono>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace logz {
    // ------------------------ ENUMS ----------------------- //

    enum LogLevel { NONE, ERROR, INFO, WARNING, DEBUG };

    enum TimeFormat { SINCE_PROGRAM_START, TIME_AND_DATE };

    // ------------------------ CORE ------------------------ //
    class Logger;
    class DefaultLogger;
    class FastLogger;

    namespace core {
        struct Log {
            std::string message;
            LogLevel level;
            std::chrono::system_clock::time_point timestamp;

            Log() {
            }
            Log(LogLevel lvl, std::string msg) : level(lvl), message(std::move(msg)), timestamp(std::chrono::system_clock::now()) {
            }
        };

        class LoggerManager {
          public:
            static LoggerManager& instance();
            std::string getTimeString(std::chrono::system_clock::time_point now, TimeFormat timeFormat);
            const std::chrono::time_point<std::chrono::high_resolution_clock> startTime = std::chrono::high_resolution_clock::now();

            DefaultLogger& createDefaultLogger(TimeFormat timeFormat, std::string name);
            FastLogger& createFastLogger(std::string name);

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
    } // namespace core

    // ------------------------ SINKS ----------------------- //

    class Sink {
        friend class core::LoggerManager;
        friend class DefaultLogger;
        friend class FastLogger;
        friend class Logger;

      public:
        void setLogLevel(LogLevel logLevel) {
            this->logLevel = logLevel;
        }

      protected:
        LogLevel logLevel;

        Sink(LogLevel logLevel) : logLevel(logLevel) {};
        virtual void onClose() {};
        virtual void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) {};
        virtual void log(const char* message) {};
    };

    class ConsoleSink : public Sink {
      public:
        void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) override;
        void log(const char* message) override;

        ConsoleSink(bool colored, LogLevel logLevel) : Sink(logLevel), colored(colored) {
        }

      private:
        bool colored;
        static const std::map<LogLevel, const char*> levelColors;
    };

    class FileSink : public Sink {
      public:
        FileSink(std::string path, LogLevel logLevel) : Sink(logLevel), path(path), file(getFileStream(path)) {
        }
        void onClose() override;

      private:
        void log(const std::string& message, const std::string& loggerName, const std::string& timeString, LogLevel level) override;
        void log(const char* message) override;

        inline static std::map<std::string, std::unique_ptr<std::ofstream>> fileRegistry{};
        inline static std::mutex fileRegistryMutex{};
        static std::ofstream& getFileStream(const std::string& path);

        std::ofstream& file;
        std::string path;
    };

    // ----------------------- LOGGER ----------------------- //

    class Logger {
      public:
        ~Logger();

        void addSink(std::unique_ptr<Sink> sink);
        ConsoleSink& addConsoleSink(bool colored, LogLevel logLevel);
        FileSink& addFileSink(std::string path, LogLevel logLevel);

      protected:
        friend class core::LoggerManager;

        Logger(std::string name) : name(name) {};
        virtual void sinkLogs() = 0;

        const std::string name;
        std::vector<std::unique_ptr<Sink>> sinks;
    };

    class DefaultLogger : public Logger {
      public:
        bool log(LogLevel level, std::string str);

        bool warning(std::string str);
        bool info(std::string str);
        bool error(std::string str);
        bool debug(std::string str);

        template <typename... Args>
        bool logf(LogLevel level, std::format_string<Args...> fmt, Args&&... args) {
            return log(level, std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        bool warningf(std::format_string<Args...> fmt, Args&&... args) {
            return warning(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        bool infof(std::format_string<Args...> fmt, Args&&... args) {
            return info(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        bool errorf(std::format_string<Args...> fmt, Args&&... args) {
            return error(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        bool debugf(std::format_string<Args...> fmt, Args&&... args) {
            return debug(std::format(fmt, std::forward<Args>(args)...));
        }

      private:
        friend core::LoggerManager;
        std::unique_ptr<ConcurrentQueue<core::Log, 1024>> logQueue = std::make_unique<ConcurrentQueue<core::Log, 1024>>();
        TimeFormat timeFormat;

        void sinkLogs() override;

        DefaultLogger(TimeFormat timeFormat, std::string name) : Logger(name), timeFormat(timeFormat) {};
    };

    class FastLogger : public Logger {
      public:
        bool log(const char* message);
        bool logInt(int num);

      private:
        friend core::LoggerManager;

        FastLogger(std::string name) : Logger(name) {};

        void sinkLogs() override;

        std::unique_ptr<ConcurrentQueue<std::array<char, 128>, 1024>> logQueue = std::make_unique<ConcurrentQueue<std::array<char, 128>, 1024>>();
    };

    DefaultLogger& createDefaultLogger(TimeFormat timeFormat, std::string name);
    FastLogger& createFastLogger(std::string name);
} // namespace logz