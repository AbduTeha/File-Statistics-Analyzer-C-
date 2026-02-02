#include "Config.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <pwd.h>
#endif

namespace fs = std::filesystem;

void Config::print() const {
    std::cout << "  Target Directory: " << targetDirectory << std::endl;
    std::cout << "  Recursion Depth: " << (recursionDepth == -1 ? "Unlimited" : std::to_string(recursionDepth)) << std::endl;
    std::cout << "  Max Largest Files: " << maxLargestFiles << std::endl;
    std::cout << "  Skip Hidden Files: " << (skipHidden ? "Yes" : "No") << std::endl;
    std::cout << "  Skip System Files: " << (skipSystem ? "Yes" : "No") << std::endl;
    std::cout << "  Min File Size: " << minFileSize << " bytes";
    if (minFileSize > 0) {
        std::cout << " (" << (minFileSize / (1024.0 * 1024.0)) << " MB)";
    }
    std::cout << std::endl;
    
    std::string formatStr;
    switch (outputFormat) {
        case OutputFormat::TEXT: formatStr = "Text"; break;
        case OutputFormat::JSON: formatStr = "JSON"; break;
        case OutputFormat::CSV: formatStr = "CSV"; break;
        case OutputFormat::HTML: formatStr = "HTML"; break;
    }
    std::cout << "  Output Format: " << formatStr << std::endl;
    
    if (!outputFile.empty()) {
        std::cout << "  Output File: " << outputFile << std::endl;
    }
    std::cout << "  Verbose Mode: " << (verbose ? "Yes" : "No") << std::endl;
}

void Config::printHelp() {
    std::cout << "==============================================" << std::endl;
    std::cout << "         FILE STATISTICS ANALYZER" << std::endl;
    std::cout << "==============================================" << std::endl;
    std::cout << "A tool to analyze file system usage and generate statistical reports." << std::endl;
    std::cout << std::endl;
    std::cout << "Usage: fstats <directory> [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Required:" << std::endl;
    std::cout << "  <directory>              Target directory to scan" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help              Show this help message" << std::endl;
    std::cout << "  -d, --depth N           Maximum recursion depth (default: unlimited)" << std::endl;
    std::cout << "  -n, --largest N         Number of largest files to show (default: 10)" << std::endl;
    std::cout << "  -s, --min-size BYTES    Minimum file size to include" << std::endl;
    std::cout << "  -o, --output FILE       Output file (default: stdout)" << std::endl;
    std::cout << "  -f, --format FORMAT     Output format: text, json, csv, html (default: text)" << std::endl;
    std::cout << "  -v, --verbose           Verbose output" << std::endl;
    std::cout << "  --show-hidden           Include hidden files" << std::endl;
    std::cout << "  --show-system           Include system files" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  fstats C:\\Users" << std::endl;
    std::cout << "  fstats /home/user --depth 2 --format json" << std::endl;
    std::cout << "  fstats . --min-size 1048576 --largest 20" << std::endl;
    std::cout << "  fstats D:\\Projects --output report.html --format html" << std::endl;
    std::cout << "==============================================" << std::endl;
}

uint64_t parseSize(const std::string& sizeStr) {
    uint64_t size = 0;
    char unit = '\0';
    
    try {
        size = std::stoull(sizeStr);
    } catch (...) {
        // Try to parse with unit
        if (sizeStr.length() > 1) {
            std::string numPart = sizeStr.substr(0, sizeStr.length() - 1);
            unit = std::toupper(sizeStr.back());
            
            try {
                size = std::stoull(numPart);
                
                switch (unit) {
                    case 'K': size *= 1024; break;
                    case 'M': size *= 1024 * 1024; break;
                    case 'G': size *= 1024 * 1024 * 1024; break;
                    case 'T': size *= 1024LL * 1024 * 1024 * 1024; break;
                    default: break;
                }
            } catch (...) {
                return 0;
            }
        }
    }
    
    return size;
}

Config Config::parseCommandLine(int argc, char* argv[]) {
    Config config;
    
    if (argc < 2) {
        return config; // Will trigger help display
    }
    
    // First argument should be directory (not starting with -)
    int i = 1;
    if (argv[i][0] != '-') {
        config.targetDirectory = fs::absolute(fs::path(argv[i]));
        i++;
    }
    
    for (; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printHelp();
            exit(0);
        } else if (arg == "-d" || arg == "--depth") {
            if (i + 1 < argc) {
                try {
                    config.recursionDepth = std::stoi(argv[++i]);
                    if (config.recursionDepth < -1) {
                        std::cerr << "Warning: Depth cannot be negative. Using unlimited." << std::endl;
                        config.recursionDepth = -1;
                    }
                } catch (const std::exception&) {
                    std::cerr << "Error: Invalid depth value. Using unlimited." << std::endl;
                    config.recursionDepth = -1;
                }
            }
        } else if (arg == "-n" || arg == "--largest") {
            if (i + 1 < argc) {
                try {
                    config.maxLargestFiles = std::stoi(argv[++i]);
                    if (config.maxLargestFiles < 1) {
                        config.maxLargestFiles = 10;
                    }
                } catch (const std::exception&) {
                    std::cerr << "Error: Invalid largest files count. Using default (10)." << std::endl;
                    config.maxLargestFiles = 10;
                }
            }
        } else if (arg == "-s" || arg == "--min-size") {
            if (i + 1 < argc) {
                config.minFileSize = parseSize(argv[++i]);
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                config.outputFile = argv[++i];
            }
        } else if (arg == "-f" || arg == "--format") {
            if (i + 1 < argc) {
                std::string format = argv[++i];
                std::transform(format.begin(), format.end(), format.begin(), ::tolower);
                
                if (format == "json") config.outputFormat = OutputFormat::JSON;
                else if (format == "csv") config.outputFormat = OutputFormat::CSV;
                else if (format == "html") config.outputFormat = OutputFormat::HTML;
                else config.outputFormat = OutputFormat::TEXT;
            }
        } else if (arg == "-v" || arg == "--verbose") {
            config.verbose = true;
        } else if (arg == "--show-hidden") {
            config.skipHidden = false;
        } else if (arg == "--show-system") {
            config.skipSystem = false;
        } else if (arg[0] != '-') {
            // If directory wasn't set as first arg, use this
            if (config.targetDirectory.empty()) {
                config.targetDirectory = fs::absolute(fs::path(arg));
            } else {
                std::cerr << "Warning: Ignoring extra argument: " << arg << std::endl;
            }
        } else {
            std::cerr << "Warning: Unknown option: " << arg << std::endl;
        }
    }
    
    // If still no directory, show help
    if (config.targetDirectory.empty()) {
        printHelp();
        exit(1);
    }
    
    return config;
}