#ifndef REPORTGENERATOR_H
#define REPORTGENERATOR_H

#include <string>
#include <vector>
#include "Config.h"
#include "StatisticsAggregator.h"
#include "DirectoryScanner.h"

class ReportGenerator {
private:
    const Config& config;
    const DirectoryScanner::ScanResult& scanResult;
    const StatisticsAggregator& stats;
    
    std::string generateTextReport() const;
    std::string generateJsonReport() const;
    std::string generateCsvReport() const;
    std::string generateHtmlReport() const;
    
    std::string escapeJson(const std::string& str) const;
    
public:
    ReportGenerator(const Config& config, 
                   const DirectoryScanner::ScanResult& result,
                   const StatisticsAggregator& stats);
    
    std::string generateReport() const;
    void writeReportToFile(const std::string& filename) const;
};

#endif