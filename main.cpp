#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <sstream>
#include <string>
#include <queue>
#include <condition_variable>
#include <atomic>

#include "Logger.h"

std::vector<int> buffer;
std::mutex bufferMutex;
std::condition_variable bufferCv;

std::queue<std::string> commandQueue;
std::mutex queueMutex;
std::condition_variable queueCv;

std::atomic<bool> running{true};

// Class for logging
Logger logger("ProgramLogInfo.log");

// Function to log and print in console
void log(const std::string& msg, const std::string& thread_name) {
    logger.log(msg, thread_name);
    std::cout << "[" << thread_name << "] " << msg << std::endl;
}

// Function to print buffer
void printBuffer(const std::string& thread_name) {
    std::ostringstream msg;
    msg << "Buffer: [";
    for (size_t i = 0; i < buffer.size(); ++i) {
        msg << buffer[i];
        if (i + 1 < buffer.size()) msg << ", ";
    }
    msg << "]";
    log(msg.str(), thread_name);
}

// Waits for notifications and prints buffer on changes
void readerThread() {
    while (running) {
        std::unique_lock<std::mutex> lock(bufferMutex);
        bufferCv.wait(lock);
        if (!running) break;
        printBuffer("Reader");
    }
}

// Processes commands from the queue
void writerThread() {
    while (running) {
        std::unique_lock<std::mutex> lock(queueMutex);
        queueCv.wait(lock, [] { return !commandQueue.empty() || !running; });

        if (!running && commandQueue.empty()) break;

        std::string cmdLine = commandQueue.front();
        commandQueue.pop();
        lock.unlock();

        std::istringstream parseLine(cmdLine);
        std::string cmd;
        parseLine >> cmd;

        bool bufferChanged = false;

        if (cmd == "insert") {
            int value;
            parseLine >> value;
            if (parseLine) {
                std::lock_guard<std::mutex> bufLock(bufferMutex);
                buffer.push_back(value);
                log("Inserted " + std::to_string(value), "Writer");
                bufferChanged = true;
            } else {
                log("Usage: insert <int>", "Writer");
            }
        } else if (cmd == "remove") {
            int value;
            parseLine >> value;
            if (parseLine) {
                std::lock_guard<std::mutex> bufLock(bufferMutex);
                auto it = std::find(buffer.begin(), buffer.end(), value);
                if (it != buffer.end()) {
                    buffer.erase(it);
                    log("Removed " + std::to_string(value), "Writer");
                    bufferChanged = true;
                } else {
                    log("Value not found: " + std::to_string(value), "Writer");
                }
            } else {
                log("Usage: remove <int>", "Writer");
            }
        } else if (cmd == "sort") {
            std::string order;
            parseLine >> order;
            std::lock_guard<std::mutex> bufLock(bufferMutex);
            if (order == "asc") {
                std::sort(buffer.begin(), buffer.end());
                log("Sorted ascending", "Writer");
                bufferChanged = true;
            } else if (order == "desc") {
                std::sort(buffer.rbegin(), buffer.rend());
                log("Sorted descending", "Writer");
                bufferChanged = true;
            } else {
                log("Usage: sort <asc|desc>", "Writer");
            }
        } else if (cmd == "count") {
            std::lock_guard<std::mutex> bufLock(bufferMutex);
            int even = 0, odd = 0;
            for (size_t i = 0; i < buffer.size(); ++i) {
                if (i % 2 == 0) ++even;
                else ++odd;
            }
            log("Even positions: " + std::to_string(even) + ", Odd positions: " + std::to_string(odd), "Writer");
        } else if (cmd == "reverse") {
            std::lock_guard<std::mutex> bufLock(bufferMutex);
            std::reverse(buffer.begin(), buffer.end());
            log("Buffer reversed", "Writer");
            bufferChanged = true;
        } else if (cmd == "print") {
            std::lock_guard<std::mutex> bufLock(bufferMutex);
            printBuffer("Writer");
        } else if (cmd == "clearlog") {
            logger.clear(0);
            log("Log file cleared", "Writer");
        } else if (cmd == "clearlogdays") {
            int days;
            parseLine >> days;
            if (parseLine && days > 0) {
                logger.clear(days);
                log("Log file: removed entries older than " + std::to_string(days) + " days", "Writer");
            } else {
                log("Usage: clearlogdays <days>", "Writer");
            }
        } else if (cmd == "exit") {
            running = false;
            bufferCv.notify_all();
            queueCv.notify_all();
            log("Exiting...", "Writer");
        } else {
            log("Unknown command: " + cmd, "Writer");
        }

        if (bufferChanged) {
            bufferCv.notify_one();
        }
    }
}

int main() {
    log("Application started. Type 'help' for commands.", "Main");

    // Print initial buffer
    {
        std::lock_guard<std::mutex> bufLock(bufferMutex);
        printBuffer("Main");
    }

    std::thread reader(readerThread);
    std::thread writer(writerThread);

    std::string consoleLine;
    while (running) {
        std::getline(std::cin, consoleLine);
        if (consoleLine.empty()) continue;
        if (consoleLine == "help") {
            std::cout << "Commands:\n"
                      << "  insert <int>        - Insert value\n"
                      << "  remove <int>        - Remove value\n"
                      << "  sort asc|desc       - Sort buffer\n"
                      << "  count               - Count even/odd positions\n"
                      << "  reverse             - Reverse buffer\n"
                      << "  print               - Print buffer\n"
                      << "  clearlog            - Clear log file\n"
                      << "  clearlogdays <days> - Remove log entries older than <days>\n"
                      << "  exit                - Exit\n";
            continue;
        }
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            commandQueue.push(consoleLine);
        }
        queueCv.notify_one();
    }

    // Ensure threads exit
    queueCv.notify_all();
    bufferCv.notify_all();

    if (writer.joinable()) writer.join();
    if (reader.joinable()) reader.join();

    log("Application finished.", "Main");
    return 0;
}
