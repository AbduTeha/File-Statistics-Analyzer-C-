#include "FileAnalyzer.h"
#include <iomanip>
#include <sstream>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#include <aclapi.h>
#else
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#endif

namespace fs = std::filesystem;

// Helper function to get human-readable size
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

// FileInfo methods
std::string FileInfo::sizeReadable() const {
    return formatSize(sizeBytes);
}

std::string FileInfo::creationDateStr() const {
    auto t = std::chrono::system_clock::to_time_t(creationTime);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string FileInfo::modificationDateStr() const {
    auto t = std::chrono::system_clock::to_time_t(modificationTime);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

FileSizeCategory FileInfo::categorizeSize(uint64_t sizeBytes) {
    if (sizeBytes < 1024) return FileSizeCategory::TINY;                // < 1KB
    else if (sizeBytes < 1024 * 1024) return FileSizeCategory::SMALL;   // < 1MB
    else if (sizeBytes < 100 * 1024 * 1024) return FileSizeCategory::MEDIUM; // < 100MB
    else if (sizeBytes < 1024 * 1024 * 1024) return FileSizeCategory::LARGE; // < 1GB
    else return FileSizeCategory::HUGE;                                 // >= 1GB
}

FileAgeCategory FileInfo::categorizeAge(const std::chrono::system_clock::time_point& modTime) {
    auto now = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::hours>(now - modTime);
    auto hours = duration.count();
    
    if (hours < 24) return FileAgeCategory::TODAY;
    else if (hours < 24 * 7) return FileAgeCategory::THIS_WEEK;
    else if (hours < 24 * 30) return FileAgeCategory::THIS_MONTH;
    else if (hours < 24 * 365) return FileAgeCategory::THIS_YEAR;
    else return FileAgeCategory::OLDER;
}

FileInfo FileInfo::analyze(const fs::path& filepath, bool getOwnerInfo) {
    FileInfo info;
    info.path = filepath;
    info.filename = filepath.filename().string();
    
    if (filepath.has_extension()) {
        info.extension = filepath.extension().string();
        // Remove the dot from extension
        if (!info.extension.empty() && info.extension[0] == '.') {
            info.extension = info.extension.substr(1);
        }
    } else {
        info.extension = "";
    }
    
    try {
        // Get file status
        std::error_code ec;
        auto status = fs::status(filepath, ec);
        
        if (ec) {
            // If we can't get status, return minimal info
            info.sizeBytes = 0;
            return info;
        }
        
        // Get file size
        info.sizeBytes = fs::file_size(filepath, ec);
        if (ec) info.sizeBytes = 0;
        
        // Get modification time
        auto ftime = fs::last_write_time(filepath, ec);
        if (!ec) {
            // Convert file_time_type to system_clock::time_point
            info.modificationTime = std::chrono::file_clock::to_sys(ftime);
        } else {
            info.modificationTime = std::chrono::system_clock::now();
        }
        
        // Try to get creation time (platform specific)
        info.creationTime = info.modificationTime; // Default to modification time
        
        #ifdef _WIN32
        // Windows-specific creation time
        HANDLE hFile = CreateFileW(filepath.wstring().c_str(), 
                                  GENERIC_READ, 
                                  FILE_SHARE_READ, 
                                  NULL, 
                                  OPEN_EXISTING, 
                                  FILE_ATTRIBUTE_NORMAL, 
                                  NULL);
        if (hFile != INVALID_HANDLE_VALUE) {
            FILETIME ftCreate, ftAccess, ftWrite;
            if (GetFileTime(hFile, &ftCreate, &ftAccess, &ftWrite)) {
                // Convert FILETIME to system_clock::time_point
                ULARGE_INTEGER ull;
                ull.LowPart = ftCreate.dwLowDateTime;
                ull.HighPart = ftCreate.dwHighDateTime;
                
                auto fileTime = ull.QuadPart;
                const auto FILETIME_EPOCH = 0x19DB1DED53E8000; // January 1, 1601
                const auto HUNDREDS_OF_NANOSECONDS = 10000000;
                
                auto nanoseconds = (fileTime - FILETIME_EPOCH) * 100;
                auto duration = std::chrono::nanoseconds(nanoseconds);
                info.creationTime = std::chrono::system_clock::time_point(
                    std::chrono::duration_cast<std::chrono::system_clock::duration>(
                        duration - std::chrono::hours(11644473600) // Convert to Unix epoch
                    )
                );
            }
            CloseHandle(hFile);
        }
        #endif
        
        // Categorize file
        info.sizeCategory = categorizeSize(info.sizeBytes);
        info.ageCategory = categorizeAge(info.modificationTime);
        
        // Get permissions
        info.permissions = "";
        auto perms = status.permissions();
        
        info.permissions += ((perms & fs::perms::owner_read) != fs::perms::none) ? "r" : "-";
        info.permissions += ((perms & fs::perms::owner_write) != fs::perms::none) ? "w" : "-";
        info.permissions += ((perms & fs::perms::owner_exec) != fs::perms::none) ? "x" : "-";
        info.permissions += ((perms & fs::perms::group_read) != fs::perms::none) ? "r" : "-";
        info.permissions += ((perms & fs::perms::group_write) != fs::perms::none) ? "w" : "-";
        info.permissions += ((perms & fs::perms::group_exec) != fs::perms::none) ? "x" : "-";
        info.permissions += ((perms & fs::perms::others_read) != fs::perms::none) ? "r" : "-";
        info.permissions += ((perms & fs::perms::others_write) != fs::perms::none) ? "w" : "-";
        info.permissions += ((perms & fs::perms::others_exec) != fs::perms::none) ? "x" : "-";
        
        // Get owner info if requested
        if (getOwnerInfo) {
            #ifdef _WIN32
            // Windows owner info
            PSID pSidOwner = NULL;
            PSECURITY_DESCRIPTOR pSD = NULL;
            DWORD dwSize = 0;
            
            if (GetFileSecurityW(filepath.wstring().c_str(), 
                                OWNER_SECURITY_INFORMATION, 
                                pSD, 0, &dwSize) || GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
                pSD = (PSECURITY_DESCRIPTOR)LocalAlloc(LPTR, dwSize);
                if (pSD && GetFileSecurityW(filepath.wstring().c_str(), 
                                           OWNER_SECURITY_INFORMATION, 
                                           pSD, dwSize, &dwSize)) {
                    BOOL bDefaulted;
                    if (GetSecurityDescriptorOwner(pSD, &pSidOwner, &bDefaulted)) {
                        TCHAR szOwnerName[256];
                        TCHAR szDomainName[256];
                        DWORD dwOwnerNameSize = 256;
                        DWORD dwDomainSize = 256;
                        SID_NAME_USE sidType;
                        
                        if (LookupAccountSid(NULL, pSidOwner, szOwnerName, 
                                            &dwOwnerNameSize, szDomainName, 
                                            &dwDomainSize, &sidType)) {
                            info.owner = szOwnerName;
                        }
                    }
                }
                if (pSD) LocalFree(pSD);
            }
            #else
            // Linux/Unix owner info
            struct stat fileStat;
            if (stat(filepath.c_str(), &fileStat) == 0) {
                struct passwd *pw = getpwuid(fileStat.st_uid);
                if (pw) {
                    info.owner = pw->pw_name;
                }
            }
            #endif
        }
        
    } catch (const std::exception& e) {
        // If any error occurs, return minimal info
        info.sizeBytes = 0;
        info.permissions = "?????????";
    }
    
    return info;
}