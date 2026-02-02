#ifndef DIRECTORYSCANNER_H
#define DIRECTORYSCANNER_H

#include <vector>
#include <filesystem>
#include <functional>
#include <atomic>
#include "FileAnalyzer.h"
#include "Config.h"

namespace fs = std::filesystem;

class DirectoryScanner {
private:
    std::atomic<uint64_t> filesScanned{0};
    std::atomic<uint64_t> directoriesScanned{0};
    std::atomic<uint64_t> errorsEncountered{0};
    
    bool shouldSkipFile(const fs::path& path, const Config& config) const;
    bool matchesPattern(const std::string& filename, const std::vector<std::string>& patterns) const;
    
public:
    struct ScanResult {
        std::vector<FileInfo> files;
        uint64_t totalFiles = 0;
        uint64_t totalDirectories = 0;
        uint64_t totalSizeBytes = 0;
        uint64_t scanErrors = 0;
        std::chrono::milliseconds scanDuration{0};
        
        void clear();
    };
    
    ScanResult scanDirectory(const Config& config);
    void scanRecursive(const fs::path& dir, 
                      ScanResult& result, 
                      const Config& config, 
                      int currentDepth = 0);
    
    uint64_t getFilesScanned() const { return filesScanned.load(); }
    uint64_t getDirectoriesScanned() const { return directoriesScanned.load(); }
    uint64_t getErrorsEncountered() const { return errorsEncountered.load(); }
};

#endif