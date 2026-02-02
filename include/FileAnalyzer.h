#ifndef FILEANALYZER_H
#define FILEANALYZER_H

#include <string>
#include <filesystem>
#include <chrono>
#include <cstdint>

namespace fs = std::filesystem;

enum class FileSizeCategory {
    TINY,       // 0-1KB
    SMALL,      // 1KB-1MB
    MEDIUM,     // 1MB-100MB
    LARGE,      // 100MB-1GB
    HUGE        // 1GB+
};

enum class FileAgeCategory {
    TODAY,
    THIS_WEEK,
    THIS_MONTH,
    THIS_YEAR,
    OLDER
};

struct FileInfo {
    fs::path path;
    std::string filename;
    std::string extension;
    uint64_t sizeBytes = 0;
    std::chrono::system_clock::time_point creationTime;
    std::chrono::system_clock::time_point modificationTime;
    std::string permissions;
    std::string owner;
    
    FileSizeCategory sizeCategory;
    FileAgeCategory ageCategory;
    
    // Human readable strings
    std::string sizeReadable() const;
    std::string creationDateStr() const;
    std::string modificationDateStr() const;
    
    static FileInfo analyze(const fs::path& filepath, bool getOwnerInfo = false);
    static FileSizeCategory categorizeSize(uint64_t sizeBytes);
    static FileAgeCategory categorizeAge(const std::chrono::system_clock::time_point& modTime);
};

#endifs