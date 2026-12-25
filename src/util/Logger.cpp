#include "util/Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace fkgames {

namespace {

std::string nowString() {
    using clock = std::chrono::system_clock;
    const auto t = clock::to_time_t(clock::now());
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace

std::mutex& Logger::mutex() {
    static std::mutex m;
    return m;
}

std::vector<LogEntry>& Logger::history() {
    static std::vector<LogEntry> h;
    return h;
}

std::vector<Logger::Sink>& Logger::sinks() {
    static std::vector<Sink> s;
    return s;
}

LogLevel& Logger::minLevel() {
    static LogLevel lvl = LogLevel::Debug;
    return lvl;
}

void Logger::setLevel(LogLevel minLevel) {
    std::lock_guard lock(mutex());
    Logger::minLevel() = minLevel;
}

void Logger::addSink(Sink sink) {
    std::lock_guard lock(mutex());
    sinks().push_back(std::move(sink));
}

void Logger::clearSinks() {
    std::lock_guard lock(mutex());
    sinks().clear();
}

void Logger::logMessage(LogLevel level, std::string_view msg) {
    std::lock_guard lock(mutex());
    if (static_cast<int>(level) < static_cast<int>(minLevel())) {
        return;
    }
    LogEntry e;
    e.level = level;
    e.timestamp = nowString();
    e.message = std::string(msg);
    history().push_back(e);
    for (auto& sink : sinks()) {
        sink(e);
    }
}

void Logger::debug(std::string_view msg) { logMessage(LogLevel::Debug, msg); }
void Logger::info(std::string_view msg) { logMessage(LogLevel::Info, msg); }
void Logger::warning(std::string_view msg) { logMessage(LogLevel::Warning, msg); }
void Logger::error(std::string_view msg) { logMessage(LogLevel::Error, msg); }

std::vector<LogEntry> Logger::snapshot() {
    std::lock_guard lock(mutex());
    return history();
}

void Logger::clearHistory() {
    std::lock_guard lock(mutex());
    history().clear();
}

} // namespace fkgames
