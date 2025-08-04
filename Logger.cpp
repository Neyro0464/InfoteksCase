#include "Logger.h"
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <vector>
#include <fstream>
#include <iostream>  // For debugging if needed

Logger::Logger(const std::string& filePath) : logFilePath{filePath} {
    fileHandle.open(logFilePath, std::ios::app);
}

void Logger::log(const std::string& msg, const std::string& thread_name) {
    std::lock_guard<std::mutex> lock(mtx);
    if (fileHandle.is_open()) {
        fileHandle << "[" << currentDateTime() << "][" << thread_name << "] " << msg << std::endl;
        fileHandle.flush();
    }
}

std::string Logger::currentDateTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t t_c = std::chrono::system_clock::to_time_t(now);
    std::tm* tm_ptr = std::localtime(&t_c);
    std::ostringstream oss;
    oss << std::put_time(tm_ptr, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

bool Logger::isOlderThanDays(const std::string& logLine, int days) {
    if (logLine.size() < 21 || logLine[0] != '[') return false;
    std::string dateStr = logLine.substr(1, 19);
    std::tm tm = {};
    std::istringstream iss(dateStr);
    iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    if (iss.fail()) return false;

    auto log_time = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    auto now = std::chrono::system_clock::now();
    auto diff = std::chrono::duration_cast<std::chrono::hours>(now - log_time).count();
    return diff > (24 * days);
}

void Logger::clear(int days) {
    std::lock_guard<std::mutex> lock(mtx);
    if (fileHandle.is_open()) {
        fileHandle.close();
    }

    std::ifstream ifs(logFilePath);
    std::vector<std::string> freshLogs;
    std::string line;
    while (std::getline(ifs, line)) {
        if (days == 0 || !isOlderThanDays(line, days)) {
            freshLogs.push_back(line);
        }
    }
    ifs.close();

    std::ofstream ofs(logFilePath, std::ios::trunc);
    for (const auto& l : freshLogs) {
        ofs << l << std::endl;
    }
    ofs.close();

    fileHandle.open(logFilePath, std::ios::app);
}
