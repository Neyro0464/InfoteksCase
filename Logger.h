#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>

class Logger
{
public:
    /*
     * @param: file path where log file will be created/opened.
     */
    Logger(const std::string& filePath);
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger& operator=(Logger&&) noexcept;

    /*
     * Save logs in file
     * @param1: log message for saving
     * @param2: thread name that cause log message
     */
    void log(const std::string& msg, const std::string& thread_name);
    /*
     * Сlears lines in the log file with a date exceeding the number of days in the parameter
     * @param1: the number of days since the last log. If days = 0 => full clear log file.
     */
    void clear(int days = 5);
private:
    std::string logFilePath;
    std::ofstream fileHandle;

    std::mutex mtx;
    std::string currentDateTime();
    /*
     * Checking dates in log file. Used for clear old logs
     * @param1: log string which will be checked
     * @param2:
     */
    bool isOlderThanDays(const std::string& logLine, int days);
};

#endif // LOGGER_H
