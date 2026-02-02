#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>
#include <filesystem>
#include <memory>

namespace fs = std::filesystem;

enum class OutputFormat {
    TEXT,
    JSON,
    CSV,
    HTML
};

struct Config {
    fs::path targetDirectory;
    int recursionDepth = -1;  // -1 for unlimited
    size_t maxLargestFiles = 10;
    bool skipHidden = true;
    bool skipSystem = true;
    uint64_t minFileSize = 0;  // in bytes
    OutputFormat outputFormat = OutputFormat::TEXT;
    std::string outputFile;
    bool verbose = false;
    
    std::vector<std::string> includePatterns;
    std::vector<std::string> excludePatterns;
    
    void print() const;
    static Config parseCommandLine(int argc, char* argv[]);
    static void printHelp();
};

#endif