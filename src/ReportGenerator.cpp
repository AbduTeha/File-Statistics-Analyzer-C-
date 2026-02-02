#include "ReportGenerator.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <pwd.h>
#endif

ReportGenerator::ReportGenerator(const Config& config,
                               const DirectoryScanner::ScanResult& result,
                               const StatisticsAggregator& stats)
    : config(config), scanResult(result), stats(stats) {
}

std::string ReportGenerator::escapeJson(const std::string& str) const {
    std::stringstream ss;
    
    for (char c : str) {
        switch (c) {
            case '"': ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b"; break;
            case '\f': ss << "\\f"; break;
            case '\n': ss << "\\n"; break;
            case '\r': ss << "\\r"; break;
            case '\t': ss << "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) {
                    // Control character, escape as Unicode
                    ss << "\\u" << std::hex << std::setw(4) << std::setfill('0') 
                       << static_cast<int>(c);
                } else {
                    ss << c;
                }
        }
    }
    
    return ss.str();
}

std::string ReportGenerator::generateTextReport() const {
    std::stringstream ss;
    
    // Get current time
    auto now = std::chrono::system_clock::now();
    auto now_time = std::chrono::system_clock::to_time_t(now);
    
    // Header
    ss << "============================================================\n";
    ss << "              FILE STATISTICS ANALYZER REPORT\n";
    ss << "============================================================\n\n";
    
    // Scan Information
    ss << "SCAN INFORMATION\n";
    ss << "----------------\n";
    ss << "Scan Date:       " << std::put_time(std::localtime(&now_time), "%Y-%m-%d %H:%M:%S") << "\n";
    ss << "Target Directory: " << config.targetDirectory.string() << "\n";
    ss << "Scan Duration:    " << scanResult.scanDuration.count() << " ms\n";
    ss << "Directories:      " << scanResult.totalDirectories << "\n";
    ss << "Files Found:      " << scanResult.totalFiles << "\n";
    ss << "Total Size:       " << formatSize(scanResult.totalSizeBytes) << "\n";
    ss << "Average File Size: " << formatSize(static_cast<uint64_t>(stats.getAverageFileSize())) << "\n";
    ss << "Scan Errors:      " << scanResult.scanErrors << "\n\n";
    
    if (scanResult.files.empty()) {
        ss << "No files found matching the criteria.\n";
        return ss.str();
    }
    
    // Size Distribution
    ss << "SIZE DISTRIBUTION\n";
    ss << "-----------------\n";
    auto sizeDist = stats.getSizeDistribution();
    for (const auto& range : sizeDist) {
        ss << std::left << std::setw(20) << range.rangeName 
           << ": " << std::right << std::setw(8) << range.count 
           << " files (" << std::fixed << std::setprecision(1) << range.percentage << "%)\n";
    }
    ss << "\n";
    
    // File Type Distribution
    ss << "FILE TYPE DISTRIBUTION (Top 10)\n";
    ss << "-------------------------------\n";
    auto extStats = stats.getExtensionStats(10);
    for (size_t i = 0; i < extStats.size(); i++) {
        ss << std::left << std::setw(3) << (i + 1) << ". "
           << std::setw(15) << (extStats[i].extension.empty() ? "(no ext)" : extStats[i].extension)
           << ": " << std::right << std::setw(8) << extStats[i].count 
           << " files, " << std::setw(12) << formatSize(extStats[i].totalSizeBytes)
           << " (" << std::fixed << std::setprecision(1) << extStats[i].percentage << "%)\n";
    }
    ss << "\n";
    
    // Largest Files
    ss << "LARGEST FILES (Top " << config.maxLargestFiles << ")\n";
    ss << "----------------------------------------\n";
    auto largestFiles = stats.getLargestFiles(config.maxLargestFiles);
    for (size_t i = 0; i < largestFiles.size(); i++) {
        ss << std::left << std::setw(3) << (i + 1) << ". "
           << std::setw(40) << largestFiles[i].filename 
           << " " << std::right << std::setw(12) << largestFiles[i].sizeReadable() << "\n";
        ss << "     Path: " << largestFiles[i].path.string() << "\n";
        ss << "     Modified: " << largestFiles[i].modificationDateStr() << "\n";
    }
    ss << "\n";
    
    // Age Distribution
    ss << "AGE DISTRIBUTION\n";
    ss << "----------------\n";
    auto ageDist = stats.getAgeDistribution();
    for (const auto& range : ageDist) {
        ss << std::left << std::setw(15) << range.rangeName 
           << ": " << std::right << std::setw(8) << range.count 
           << " files (" << std::fixed << std::setprecision(1) << range.percentage << "%)\n";
    }
    ss << "\n";
    
    // Oldest and Newest Files
    auto [oldest, newest] = stats.getOldestAndNewest();
    ss << "OLDEST FILE:  " << oldest.filename << " (" << oldest.modificationDateStr() << ")\n";
    ss << "NEWEST FILE:  " << newest.filename << " (" << newest.modificationDateStr() << ")\n\n";
    
    // Directory Hierarchy (Top 10 largest)
    ss << "LARGEST DIRECTORIES (Top 10)\n";
    ss << "----------------------------\n";
    auto dirStats = stats.getDirectoryStats();
    size_t dirCount = std::min(size_t(10), dirStats.size());
    for (size_t i = 0; i < dirCount; i++) {
        ss << std::left << std::setw(3) << (i + 1) << ". "
           << std::setw(50) << dirStats[i].path 
           << " " << std::right << std::setw(8) << dirStats[i].fileCount 
           << " files, " << std::setw(12) << formatSize(dirStats[i].totalSizeBytes) << "\n";
    }
    
    // Footer
    ss << "\n============================================================\n";
    ss << "Report generated by File Statistics Analyzer\n";
    ss << "============================================================\n";
    
    return ss.str();
}

std::string ReportGenerator::generateJsonReport() const {
    std::stringstream ss;
    
    // Get current time
    auto now = std::chrono::system_clock::now();
    auto now_time = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm = *std::localtime(&now_time);
    
    char timeBuf[100];
    strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &now_tm);
    
    ss << "{\n";
    
    // Metadata
    ss << "  \"metadata\": {\n";
    ss << "    \"scanDate\": \"" << timeBuf << "\",\n";
    ss << "    \"targetDirectory\": \"" << escapeJson(config.targetDirectory.string()) << "\",\n";
    ss << "    \"scanDurationMs\": " << scanResult.scanDuration.count() << ",\n";
    ss << "    \"recursionDepth\": " << config.recursionDepth << ",\n";
    ss << "    \"minFileSize\": " << config.minFileSize << "\n";
    ss << "  },\n";
    
    // Summary
    ss << "  \"summary\": {\n";
    ss << "    \"totalFiles\": " << scanResult.totalFiles << ",\n";
    ss << "    \"totalDirectories\": " << scanResult.totalDirectories << ",\n";
    ss << "    \"totalSizeBytes\": " << scanResult.totalSizeBytes << ",\n";
    ss << "    \"totalSizeReadable\": \"" << formatSize(scanResult.totalSizeBytes) << "\",\n";
    ss << "    \"averageFileSize\": " << stats.getAverageFileSize() << ",\n";
    ss << "    \"scanErrors\": " << scanResult.scanErrors << "\n";
    ss << "  },\n";
    
    // Size Distribution
    ss << "  \"sizeDistribution\": [\n";
    auto sizeDist = stats.getSizeDistribution();
    for (size_t i = 0; i < sizeDist.size(); i++) {
        ss << "    {\n";
        ss << "      \"category\": \"" << sizeDist[i].rangeName << "\",\n";
        ss << "      \"count\": " << sizeDist[i].count << ",\n";
        ss << "      \"totalSizeBytes\": " << sizeDist[i].totalSizeBytes << ",\n";
        ss << "      \"percentage\": " << sizeDist[i].percentage << "\n";
        ss << "    }" << (i < sizeDist.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ],\n";
    
    // File Type Distribution
    ss << "  \"fileTypeDistribution\": [\n";
    auto extStats = stats.getExtensionStats(15);
    for (size_t i = 0; i < extStats.size(); i++) {
        ss << "    {\n";
        ss << "      \"extension\": \"" << escapeJson(extStats[i].extension) << "\",\n";
        ss << "      \"count\": " << extStats[i].count << ",\n";
        ss << "      \"totalSizeBytes\": " << extStats[i].totalSizeBytes << ",\n";
        ss << "      \"percentage\": " << extStats[i].percentage << "\n";
        ss << "    }" << (i < extStats.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ],\n";
    
    // Largest Files
    ss << "  \"largestFiles\": [\n";
    auto largestFiles = stats.getLargestFiles(config.maxLargestFiles);
    for (size_t i = 0; i < largestFiles.size(); i++) {
        ss << "    {\n";
        ss << "      \"filename\": \"" << escapeJson(largestFiles[i].filename) << "\",\n";
        ss << "      \"path\": \"" << escapeJson(largestFiles[i].path.string()) << "\",\n";
        ss << "      \"sizeBytes\": " << largestFiles[i].sizeBytes << ",\n";
        ss << "      \"sizeReadable\": \"" << largestFiles[i].sizeReadable() << "\",\n";
        ss << "      \"modifiedDate\": \"" << largestFiles[i].modificationDateStr() << "\",\n";
        ss << "      \"extension\": \"" << escapeJson(largestFiles[i].extension) << "\"\n";
        ss << "    }" << (i < largestFiles.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ],\n";
    
    // Age Distribution
    ss << "  \"ageDistribution\": [\n";
    auto ageDist = stats.getAgeDistribution();
    for (size_t i = 0; i < ageDist.size(); i++) {
        ss << "    {\n";
        ss << "      \"category\": \"" << ageDist[i].rangeName << "\",\n";
        ss << "      \"count\": " << ageDist[i].count << ",\n";
        ss << "      \"totalSizeBytes\": " << ageDist[i].totalSizeBytes << ",\n";
        ss << "      \"percentage\": " << ageDist[i].percentage << "\n";
        ss << "    }" << (i < ageDist.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ],\n";
    
    // Oldest and Newest
    auto [oldest, newest] = stats.getOldestAndNewest();
    ss << "  \"oldestNewest\": {\n";
    ss << "    \"oldest\": {\n";
    ss << "      \"filename\": \"" << escapeJson(oldest.filename) << "\",\n";
    ss << "      \"path\": \"" << escapeJson(oldest.path.string()) << "\",\n";
    ss << "      \"sizeBytes\": " << oldest.sizeBytes << ",\n";
    ss << "      \"modifiedDate\": \"" << oldest.modificationDateStr() << "\"\n";
    ss << "    },\n";
    ss << "    \"newest\": {\n";
    ss << "      \"filename\": \"" << escapeJson(newest.filename) << "\",\n";
    ss << "      \"path\": \"" << escapeJson(newest.path.string()) << "\",\n";
    ss << "      \"sizeBytes\": " << newest.sizeBytes << ",\n";
    ss << "      \"modifiedDate\": \"" << newest.modificationDateStr() << "\"\n";
    ss << "    }\n";
    ss << "  }\n";
    
    ss << "}\n";
    
    return ss.str();
}

std::string ReportGenerator::generateCsvReport() const {
    std::stringstream ss;
    
    // Header
    ss << "File Statistics Report\n";
    ss << "Generated:," << std::put_time(std::localtime(&std::time(nullptr)), "%Y-%m-%d %H:%M:%S") << "\n";
    ss << "Target Directory:," << config.targetDirectory.string() << "\n\n";
    
    // Summary
    ss << "SUMMARY\n";
    ss << "Total Files," << scanResult.totalFiles << "\n";
    ss << "Total Directories," << scanResult.totalDirectories << "\n";
    ss << "Total Size (bytes)," << scanResult.totalSizeBytes << "\n";
    ss << "Average File Size (bytes)," << stats.getAverageFileSize() << "\n";
    ss << "Scan Duration (ms)," << scanResult.scanDuration.count() << "\n";
    ss << "Scan Errors," << scanResult.scanErrors << "\n\n";
    
    // Size Distribution
    ss << "SIZE DISTRIBUTION\n";
    ss << "Category,Count,Total Size (bytes),Percentage\n";
    auto sizeDist = stats.getSizeDistribution();
    for (const auto& range : sizeDist) {
        ss << range.rangeName << "," << range.count << "," 
           << range.totalSizeBytes << "," << range.percentage << "\n";
    }
    ss << "\n";
    
    // File Type Distribution
    ss << "FILE TYPE DISTRIBUTION\n";
    ss << "Extension,Count,Total Size (bytes),Percentage\n";
    auto extStats = stats.getExtensionStats(20);
    for (const auto& ext : extStats) {
        ss << (ext.extension.empty() ? "(no extension)" : ext.extension) << "," 
           << ext.count << "," << ext.totalSizeBytes << "," << ext.percentage << "\n";
    }
    ss << "\n";
    
    // Largest Files
    ss << "LARGEST FILES\n";
    ss << "Rank,Filename,Path,Size (bytes),Size (readable),Modified Date,Extension\n";
    auto largestFiles = stats.getLargestFiles(config.maxLargestFiles);
    for (size_t i = 0; i < largestFiles.size(); i++) {
        ss << (i + 1) << "," 
           << largestFiles[i].filename << ","
           << "\"" << largestFiles[i].path.string() << "\","
           << largestFiles[i].sizeBytes << ","
           << largestFiles[i].sizeReadable() << ","
           << largestFiles[i].modificationDateStr() << ","
           << (largestFiles[i].extension.empty() ? "(no extension)" : largestFiles[i].extension)
           << "\n";
    }
    
    return ss.str();
}

std::string ReportGenerator::generateHtmlReport() const {
    std::stringstream ss;
    
    // Get current time
    auto now = std::chrono::system_clock::now();
    auto now_time = std::chrono::system_clock::to_time_t(now);
    
    ss << "<!DOCTYPE html>\n";
    ss << "<html lang=\"en\">\n";
    ss << "<head>\n";
    ss << "    <meta charset=\"UTF-8\">\n";
    ss << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    ss << "    <title>File Statistics Report</title>\n";
    ss << "    <style>\n";
    ss << "        * { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; padding: 0; box-sizing: border-box; }\n";
    ss << "        body { background: #f5f5f5; color: #333; line-height: 1.6; padding: 20px; }\n";
    ss << "        .container { max-width: 1200px; margin: 0 auto; background: white; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); padding: 30px; }\n";
    ss << "        .header { text-align: center; margin-bottom: 30px; border-bottom: 3px solid #4CAF50; padding-bottom: 20px; }\n";
    ss << "        .header h1 { color: #2c3e50; font-size: 2.5em; margin-bottom: 10px; }\n";
    ss << "        .header p { color: #7f8c8d; font-size: 1.1em; }\n";
    ss << "        .section { margin-bottom: 30px; padding: 20px; background: #f8f9fa; border-radius: 8px; border-left: 4px solid #4CAF50; }\n";
    ss << "        .section h2 { color: #2c3e50; margin-bottom: 15px; font-size: 1.5em; }\n";
    ss << "        .stats-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 15px; margin-bottom: 20px; }\n";
    ss << "        .stat-card { background: white; padding: 15px; border-radius: 6px; box-shadow: 0 1px 3px rgba(0,0,0,0.1); text-align: center; }\n";
    ss << "        .stat-card .value { font-size: 1.8em; font-weight: bold; color: #4CAF50; }\n";
    ss << "        .stat-card .label { font-size: 0.9em; color: #7f8c8d; margin-top: 5px; }\n";
    ss << "        table { width: 100%; border-collapse: collapse; margin-top: 15px; }\n";
    ss << "        th { background: #4CAF50; color: white; padding: 12px; text-align: left; }\n";
    ss << "        td { padding: 10px; border-bottom: 1px solid #ddd; }\n";
    ss << "        tr:hover { background: #f5f5f5; }\n";
    ss << "        .progress-bar { background: #e0e0e0; border-radius: 10px; height: 10px; margin-top: 5px; }\n";
    ss << "        .progress { background: #4CAF50; height: 100%; border-radius: 10px; }\n";
    ss << "        .footer { text-align: center; margin-top: 30px; color: #7f8c8d; font-size: 0.9em; padding-top: 20px; border-top: 1px solid #ddd; }\n";
    ss << "        .error { color: #e74c3c; background: #ffe6e6; padding: 10px; border-radius: 5px; margin: 10px 0; }\n";
    ss << "        .success { color: #27ae60; background: #e6ffe6; padding: 10px; border-radius: 5px; margin: 10px 0; }\n";
    ss << "        @media (max-width: 768px) { .stats-grid { grid-template-columns: 1fr; } }\n";
    ss << "    </style>\n";
    ss << "</head>\n";
    ss << "<body>\n";
    ss << "    <div class=\"container\">\n";
    ss << "        <div class=\"header\">\n";
    ss << "            <h1>📊 File Statistics Analyzer Report</h1>\n";
    ss << "            <p>Generated on " << std::put_time(std::localtime(&now_time), "%Y-%m-%d at %H:%M:%S") << "</p>\n";
    ss << "            <p>Target Directory: <strong>" << config.targetDirectory.string() << "</strong></p>\n";
    ss << "        </div>\n";
    
    // Summary Section
    ss << "        <div class=\"section\">\n";
    ss << "            <h2>📈 Scan Summary</h2>\n";
    ss << "            <div class=\"stats-grid\">\n";
    ss << "                <div class=\"stat-card\">\n";
    ss << "                    <div class=\"value\">" << scanResult.totalFiles << "</div>\n";
    ss << "                    <div class=\"label\">Total Files</div>\n";
    ss << "                </div>\n";
    ss << "                <div class=\"stat-card\">\n";
    ss << "                    <div class=\"value\">" << scanResult.totalDirectories << "</div>\n";
    ss << "                    <div class=\"label\">Directories</div>\n";
    ss << "                </div>\n";
    ss << "                <div class=\"stat-card\">\n";
    ss << "                    <div class=\"value\">" << formatSize(scanResult.totalSizeBytes) << "</div>\n";
    ss << "                    <div class=\"label\">Total Size</div>\n";
    ss << "                </div>\n";
    ss << "                <div class=\"stat-card\">\n";
    ss << "                    <div class=\"value\">" << formatSize(static_cast<uint64_t>(stats.getAverageFileSize())) << "</div>\n";
    ss << "                    <div class=\"label\">Average File Size</div>\n";
    ss << "                </div>\n";
    ss << "            </div>\n";
    ss << "            <p><strong>Scan Duration:</strong> " << scanResult.scanDuration.count() << " ms</p>\n";
    if (scanResult.scanErrors > 0) {
        ss << "            <div class=\"error\">\n";
        ss << "                <strong>⚠ Scan Errors:</strong> " << scanResult.scanErrors << " errors encountered during scan.\n";
        ss << "            </div>\n";
    } else {
        ss << "            <div class=\"success\">\n";
        ss << "                <strong>✓ Scan Complete:</strong> No errors encountered.\n";
        ss << "            </div>\n";
    }
    ss << "        </div>\n";
    
    if (!scanResult.files.empty()) {
        // Size Distribution Section
        ss << "        <div class=\"section\">\n";
        ss << "            <h2>📏 Size Distribution</h2>\n";
        ss << "            <table>\n";
        ss << "                <tr><th>Category</th><th>Count</th><th>Total Size</th><th>Percentage</th><th></th></tr>\n";
        auto sizeDist = stats.getSizeDistribution();
        for (const auto& range : sizeDist) {
            ss << "                <tr>\n";
            ss << "                    <td>" << range.rangeName << "</td>\n";
            ss << "                    <td>" << range.count << "</td>\n";
            ss << "                    <td>" << formatSize(range.totalSizeBytes) << "</td>\n";
            ss << "                    <td>" << std::fixed << std::setprecision(1) << range.percentage << "%</td>\n";
            ss << "                    <td><div class=\"progress-bar\"><div class=\"progress\" style=\"width: " << range.percentage << "%;\"></div></div></td>\n";
            ss << "                </tr>\n";
        }
        ss << "            </table>\n";
        ss << "        </div>\n";
        
        // File Type Distribution
        ss << "        <div class=\"section\">\n";
        ss << "            <h2>📄 File Type Distribution</h2>\n";
        ss << "            <table>\n";
        ss << "                <tr><th>Extension</th><th>Count</th><th>Total Size</th><th>Percentage</th></tr>\n";
        auto extStats = stats.getExtensionStats(10);
        for (const auto& ext : extStats) {
            ss << "                <tr>\n";
            ss << "                    <td>" << (ext.extension.empty() ? "(no extension)" : ext.extension) << "</td>\n";
            ss << "                    <td>" << ext.count << "</td>\n";
            ss << "                    <td>" << formatSize(ext.totalSizeBytes) << "</td>\n";
            ss << "                    <td>" << std::fixed << std::setprecision(1) << ext.percentage << "%</td>\n";
            ss << "                </tr>\n";
        }
        ss << "            </table>\n";
        ss << "        </div>\n";
        
        // Largest Files
        ss << "        <div class=\"section\">\n";
        ss << "            <h2>🏆 Largest Files (Top " << config.maxLargestFiles << ")</h2>\n";
        ss << "            <table>\n";
        ss << "                <tr><th>#</th><th>Filename</th><th>Size</th><th>Modified</th><th>Extension</th></tr>\n";
        auto largestFiles = stats.getLargestFiles(config.maxLargestFiles);
        for (size_t i = 0; i < largestFiles.size(); i++) {
            ss << "                <tr>\n";
            ss << "                    <td>" << (i + 1) << "</td>\n";
            ss << "                    <td><span title=\"" << largestFiles[i].path.string() << "\">" 
               << largestFiles[i].filename << "</span></td>\n";
            ss << "                    <td>" << largestFiles[i].sizeReadable() << "</td>\n";
            ss << "                    <td>" << largestFiles[i].modificationDateStr() << "</td>\n";
            ss << "                    <td>" << (largestFiles[i].extension.empty() ? "-" : largestFiles[i].extension) << "</td>\n";
            ss << "                </tr>\n";
        }
        ss << "            </table>\n";
        ss << "        </div>\n";
    } else {
        ss << "        <div class=\"section\">\n";
        ss << "            <h2>📭 No Files Found</h2>\n";
        ss << "            <p>No files were found matching the specified criteria.</p>\n";
        ss << "        </div>\n";
    }
    
    // Footer
    ss << "        <div class=\"footer\">\n";
    ss << "            <p>Report generated by <strong>File Statistics Analyzer</strong></p>\n";
    ss << "            <p>Scan completed in " << scanResult.scanDuration.count() << " ms</p>\n";
    ss << "        </div>\n";
    ss << "    </div>\n";
    ss << "</body>\n";
    ss << "</html>\n";
    
    return ss.str();
}

std::string ReportGenerator::generateReport() const {
    switch (config.outputFormat) {
        case OutputFormat::JSON:
            return generateJsonReport();
        case OutputFormat::CSV:
            return generateCsvReport();
        case OutputFormat::HTML:
            return generateHtmlReport();
        case OutputFormat::TEXT:
        default:
            return generateTextReport();
    }
}

void ReportGenerator::writeReportToFile(const std::string& filename) const {
    std::ofstream outFile(filename);
    if (!outFile) {
        throw std::runtime_error("Cannot open output file: " + filename);
    }
    
    std::string report = generateReport();
    outFile << report;
    outFile.close();
}

// Helper function defined in this file
std::string formatSize(uint64_t bytes) {
    const char* suffixes[] = {"B", "KB", "MB", "GB", "TB"};
    int suffixIndex = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && suffixIndex < 4) {
        size /= 1024.0;
        suffixIndex++;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << size << " " << suffixes[suffixIndex];
    return ss.str();
}