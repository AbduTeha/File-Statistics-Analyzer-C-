File Statistics Analyzer 🗂️
A lightweight C++ tool to analyze disk usage and generate file statistics reports.

🚀 Quick Start

1. Compile (Windows)

# Open Developer Command Prompt for VS 2022 as Administrator
cd "C:\Users\YourName\Desktop\File Statistics Analyzer C++"
# Compile
compile.bat

2. Run

# Basic scan
bin\fstats.exe C:\Users
# Scan with options
bin\fstats.exe C:\Windows --depth 2 --format json --output report.json
# Show help
bin\fstats.exe --help



📋 Features

✅ Recursive directory scanning
✅ File size analysis & statistics
✅ Multiple output formats (Text, JSON, CSV, HTML)
✅ Largest files identification
✅ File type distribution
✅ Cross-platform (Windows/Linux)


📁 Project Structure

File Statistics Analyzer C++/
├── include/     # Header files
├── src/         # Source files
├── bin/         # Compiled executable
├── compile.bat  # Windows build script
└── README.md    # This file


🔧 Compilation Commands

# Using batch script (easiest)
compile.bat
# Manual compilation
cl /EHsc /std:c++17 /I".\include" /Fe:bin\fstats.exe src\*.cpp

Linux/macOS
g++ -std=c++17 -I./include src/*.cpp -o fstats

📊 Example Output

==========================================
FILE STATISTICS REPORT
==========================================
Files: 1,234    Total: 4.7 GB    Avg: 3.9 MB
Largest: backup.zip (2.3 GB)
Top Extensions: .txt (25%), .jpg (18%), .pdf (12%)
==========================================

📝 Common Commands
# Quick scan
fstats.exe .

# Generate JSON report
fstats.exe C:\Users -f json -o usage.json

# Find largest files
fstats.exe D:\Projects --largest 20

# Scan with depth limit
fstats.exe C:\Windows --depth 1

⚠️ Troubleshooting
"cl not found": Open "Developer Command Prompt for VS 2022"

Permission errors: Run as Administrator

Compilation errors: Check all files exist in src/ and include/ folders

📄 License
Educational use - Feel free to modify and distribute.

