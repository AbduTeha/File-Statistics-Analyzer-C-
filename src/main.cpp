#include <iostream>
#include <memory>
#include <chrono>
#include <iomanip>
#include "Config.h"
#include "DirectoryScanner.h"
#include "StatisticsAggregator.h"
#include "ReportGenerator.h"

int main(int argc, char* argv[]) {
    try {
        // Parse command line arguments
        Config config = Config::parseCommandLine(argc, argv);
        
        if (config.targetDirectory.empty()) {
            Config::printHelp();
            return 1;
        }
        
        // Validate directory exists
        if (!fs::exists(config.targetDirectory)) {
            std::cerr << "Error: Directory '" << config.targetDirectory 
                     << "' does not exist." << std::endl;
            return 1;
        }
        
        if (!fs::is_directory(config.targetDirectory)) {
            std::cerr << "Error: '" << config.targetDirectory 
                     << "' is not a directory." << std::endl;
            return 1;
        }
        
        std::cout << "Starting scan of: " << config.targetDirectory << std::endl;
        if (config.verbose) {
            std::cout << "Configuration:" << std::endl;
            config.print();
        }
        
        auto scanStart = std::chrono::high_resolution_clock::now();
        
        // Perform directory scan
        DirectoryScanner scanner;
        DirectoryScanner::ScanResult scanResult = scanner.scanDirectory(config);
        
        auto scanEnd = std::chrono::high_resolution_clock::now();
        auto scanDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
            scanEnd - scanStart);
        
        scanResult.scanDuration = scanDuration;
        
        if (config.verbose) {
            std::cout << "\nScan completed in " 
                     << scanDuration.count() << "ms" << std::endl;
            std::cout << "Files scanned: " << scanResult.totalFiles << std::endl;
            std::cout << "Directories scanned: " << scanResult.totalDirectories << std::endl;
            std::cout << "Errors encountered: " << scanResult.scanErrors << std::endl;
        }
        
        if (scanResult.files.empty()) {
            std::cout << "No files found matching the criteria." << std::endl;
            return 0;
        }
        
        // Generate statistics
        StatisticsAggregator stats(scanResult.files);
        
        // Generate report
        ReportGenerator reportGen(config, scanResult, stats);
        std::string report = reportGen.generateReport();
        
        // Output report
        if (config.outputFile.empty()) {
            std::cout << report << std::endl;
        } else {
            reportGen.writeReportToFile(config.outputFile);
            std::cout << "Report written to: " << config.outputFile << std::endl;
        }
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown error occurred." << std::endl;
        return 1;
    }
}