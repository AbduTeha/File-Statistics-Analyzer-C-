#ifndef STATISTICSAGGREGATOR_H
#define STATISTICSAGGREGATOR_H

#include <vector>
#include <map>
#include <string>
#include <cstdint>
#include "FileAnalyzer.h"

struct ExtensionStats {
    std::string extension;
    uint64_t count = 0;
    uint64_t totalSizeBytes = 0;
    double percentage = 0.0;
    
    bool operator<(const ExtensionStats& other) const {
        return count > other.count;  // Sort descending by count
    }
};

struct SizeRangeStats {
    FileSizeCategory category;
    std::string rangeName;
    uint64_t count = 0;
    uint64_t totalSizeBytes = 0;
    double percentage = 0.0;
};

struct AgeRangeStats {
    FileAgeCategory category;
    std::string rangeName;
    uint64_t count = 0;
    uint64_t totalSizeBytes = 0;
    double percentage = 0.0;
};

struct DirectoryStats {
    std::string path;
    uint64_t fileCount = 0;
    uint64_t totalSizeBytes = 0;
    
    bool operator<(const DirectoryStats& other) const {
        return totalSizeBytes > other.totalSizeBytes;
    }
};

class StatisticsAggregator {
private:
    std::vector<FileInfo> allFiles;
    
public:
    StatisticsAggregator(const std::vector<FileInfo>& files);
    
    // Basic statistics
    uint64_t getTotalFiles() const;
    uint64_t getTotalSizeBytes() const;
    double getAverageFileSize() const;
    
    // Extension analysis
    std::vector<ExtensionStats> getExtensionStats(size_t topN = 5) const;
    std::map<std::string, uint64_t> getExtensionCounts() const;
    
    // Size distribution
    std::vector<SizeRangeStats> getSizeDistribution() const;
    std::pair<FileInfo, FileInfo> getSmallestAndLargest() const;
    
    // Age distribution
    std::vector<AgeRangeStats> getAgeDistribution() const;
    
    // Largest files
    std::vector<FileInfo> getLargestFiles(size_t count) const;
    
    // Directory hierarchy
    std::vector<DirectoryStats> getDirectoryStats() const;
    
    // Oldest and newest
    std::pair<FileInfo, FileInfo> getOldestAndNewest() const;
};

#endif