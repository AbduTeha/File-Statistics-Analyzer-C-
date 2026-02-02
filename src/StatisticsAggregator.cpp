#include "StatisticsAggregator.h"
#include <algorithm>
#include <numeric>
#include <map>
#include <iomanip>
#include <sstream>

StatisticsAggregator::StatisticsAggregator(const std::vector<FileInfo>& files) 
    : allFiles(files) {
}

uint64_t StatisticsAggregator::getTotalFiles() const {
    return allFiles.size();
}

uint64_t StatisticsAggregator::getTotalSizeBytes() const {
    return std::accumulate(allFiles.begin(), allFiles.end(), 0ULL,
        [](uint64_t sum, const FileInfo& file) {
            return sum + file.sizeBytes;
        });
}

double StatisticsAggregator::getAverageFileSize() const {
    if (allFiles.empty()) return 0.0;
    return static_cast<double>(getTotalSizeBytes()) / allFiles.size();
}

std::vector<ExtensionStats> StatisticsAggregator::getExtensionStats(size_t topN) const {
    std::map<std::string, ExtensionStats> extMap;
    
    for (const auto& file : allFiles) {
        std::string ext = file.extension.empty() ? "(no extension)" : file.extension;
        
        if (extMap.find(ext) == extMap.end()) {
            extMap[ext] = {ext, 0, 0, 0.0};
        }
        
        extMap[ext].count++;
        extMap[ext].totalSizeBytes += file.sizeBytes;
    }
    
    // Convert to vector and calculate percentages
    std::vector<ExtensionStats> stats;
    uint64_t totalFiles = getTotalFiles();
    
    for (auto& [ext, stat] : extMap) {
        stat.percentage = (static_cast<double>(stat.count) / totalFiles) * 100.0;
        stats.push_back(stat);
    }
    
    // Sort by count (descending)
    std::sort(stats.begin(), stats.end());
    
    // Limit to topN
    if (topN > 0 && stats.size() > topN) {
        stats.resize(topN);
    }
    
    return stats;
}

std::map<std::string, uint64_t> StatisticsAggregator::getExtensionCounts() const {
    std::map<std::string, uint64_t> counts;
    
    for (const auto& file : allFiles) {
        std::string ext = file.extension.empty() ? "(no extension)" : file.extension;
        counts[ext]++;
    }
    
    return counts;
}

std::vector<SizeRangeStats> StatisticsAggregator::getSizeDistribution() const {
    std::vector<SizeRangeStats> distribution = {
        {FileSizeCategory::TINY, "Tiny (<1KB)", 0, 0, 0.0},
        {FileSizeCategory::SMALL, "Small (1KB-1MB)", 0, 0, 0.0},
        {FileSizeCategory::MEDIUM, "Medium (1MB-100MB)", 0, 0, 0.0},
        {FileSizeCategory::LARGE, "Large (100MB-1GB)", 0, 0, 0.0},
        {FileSizeCategory::HUGE, "Huge (1GB+)", 0, 0, 0.0}
    };
    
    // Create map for easier access
    std::map<FileSizeCategory, SizeRangeStats*> distMap;
    for (auto& stat : distribution) {
        distMap[stat.category] = &stat;
    }
    
    // Count files in each category
    for (const auto& file : allFiles) {
        auto category = file.sizeCategory;
        if (distMap.find(category) != distMap.end()) {
            distMap[category]->count++;
            distMap[category]->totalSizeBytes += file.sizeBytes;
        }
    }
    
    // Calculate percentages
    uint64_t totalFiles = getTotalFiles();
    for (auto& stat : distribution) {
        stat.percentage = (static_cast<double>(stat.count) / totalFiles) * 100.0;
    }
    
    return distribution;
}

std::pair<FileInfo, FileInfo> StatisticsAggregator::getSmallestAndLargest() const {
    if (allFiles.empty()) {
        return {FileInfo(), FileInfo()};
    }
    
    auto smallest = *std::min_element(allFiles.begin(), allFiles.end(),
        [](const FileInfo& a, const FileInfo& b) {
            return a.sizeBytes < b.sizeBytes;
        });
    
    auto largest = *std::max_element(allFiles.begin(), allFiles.end(),
        [](const FileInfo& a, const FileInfo& b) {
            return a.sizeBytes < b.sizeBytes;
        });
    
    return {smallest, largest};
}

std::vector<AgeRangeStats> StatisticsAggregator::getAgeDistribution() const {
    std::vector<AgeRangeStats> distribution = {
        {FileAgeCategory::TODAY, "Today", 0, 0, 0.0},
        {FileAgeCategory::THIS_WEEK, "This Week", 0, 0, 0.0},
        {FileAgeCategory::THIS_MONTH, "This Month", 0, 0, 0.0},
        {FileAgeCategory::THIS_YEAR, "This Year", 0, 0, 0.0},
        {FileAgeCategory::OLDER, "Older", 0, 0, 0.0}
    };
    
    // Create map for easier access
    std::map<FileAgeCategory, AgeRangeStats*> distMap;
    for (auto& stat : distribution) {
        distMap[stat.category] = &stat;
    }
    
    // Count files in each category
    for (const auto& file : allFiles) {
        auto category = file.ageCategory;
        if (distMap.find(category) != distMap.end()) {
            distMap[category]->count++;
            distMap[category]->totalSizeBytes += file.sizeBytes;
        }
    }
    
    // Calculate percentages
    uint64_t totalFiles = getTotalFiles();
    for (auto& stat : distribution) {
        stat.percentage = (static_cast<double>(stat.count) / totalFiles) * 100.0;
    }
    
    return distribution;
}

std::vector<FileInfo> StatisticsAggregator::getLargestFiles(size_t count) const {
    std::vector<FileInfo> sorted = allFiles;
    
    std::sort(sorted.begin(), sorted.end(),
        [](const FileInfo& a, const FileInfo& b) {
            return a.sizeBytes > b.sizeBytes;
        });
    
    if (count > sorted.size()) {
        count = sorted.size();
    }
    
    return std::vector<FileInfo>(sorted.begin(), sorted.begin() + count);
}

std::vector<DirectoryStats> StatisticsAggregator::getDirectoryStats() const {
    std::map<std::string, DirectoryStats> dirMap;
    
    for (const auto& file : allFiles) {
        fs::path dirPath = file.path.parent_path();
        std::string dirStr = dirPath.string();
        
        if (dirMap.find(dirStr) == dirMap.end()) {
            dirMap[dirStr] = {dirStr, 0, 0};
        }
        
        dirMap[dirStr].fileCount++;
        dirMap[dirStr].totalSizeBytes += file.sizeBytes;
    }
    
    // Convert to vector and sort
    std::vector<DirectoryStats> stats;
    for (const auto& [path, stat] : dirMap) {
        stats.push_back(stat);
    }
    
    std::sort(stats.begin(), stats.end());
    return stats;
}

std::pair<FileInfo, FileInfo> StatisticsAggregator::getOldestAndNewest() const {
    if (allFiles.empty()) {
        return {FileInfo(), FileInfo()};
    }
    
    auto oldest = *std::min_element(allFiles.begin(), allFiles.end(),
        [](const FileInfo& a, const FileInfo& b) {
            return a.modificationTime < b.modificationTime;
        });
    
    auto newest = *std::max_element(allFiles.begin(), allFiles.end(),
        [](const FileInfo& a, const FileInfo& b) {
            return a.modificationTime < b.modificationTime;
        });
    
    return {oldest, newest};
}