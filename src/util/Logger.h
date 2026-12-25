#pragma once

#include <functional>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace fkgames {

enum class LogLevel { Debug, Info, Warning, Error };

struct LogEntry {
    LogLevel level{LogLevel::Info};
    std::string timestamp;
    std::string message;
};

/**
 * Basit thread-safe logger.
 * UI LogPage sink bağlayabilir; dosya sink Aşama 1'de opsiyonel.
 */
class Logger {
public:
    using Sink = std::function<void(const LogEntry&)>;

    static void setLevel(LogLevel minLevel);
    static void addSink(Sink sink);
    static void clearSinks();

    static void debug(std::string_view msg);
    static void info(std::string_view msg);
    static void warning(std::string_view msg);
    static void error(std::string_view msg);

    static std::vector<LogEntry> snapshot();
    static void clearHistory();

private:
    static void logMessage(LogLevel level, std::string_view msg);
    static std::mutex& mutex();
    static std::vector<LogEntry>& history();
    static std::vector<Sink>& sinks();
    static LogLevel& minLevel();
};

} // namespace fkgames
