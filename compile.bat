@echo off
echo ========================================
echo  FILE STATISTICS ANALYZER - COMPILATION
echo ========================================
echo.

REM Check if Visual Studio compiler is available
where cl >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: Visual Studio C++ compiler not found!
    echo.
    echo Please open "Developer Command Prompt for VS 2022" instead.
    echo Or install Visual Studio with C++ support.
    echo.
    pause
    exit /b 1
)

REM Get Visual Studio version
for /f "tokens=*" %%i in ('cl 2^>nul ^| findstr /c:"Microsoft"') do (
    echo Compiler: %%i
)

REM Create bin directory if it doesn't exist
if not exist "bin" mkdir bin

echo.
echo Step 1: Compiling all source files...
echo.

REM Compile all .cpp files
cl /EHsc /std:c++17 /I".\include" ^
   /O2 /D_WIN32_WINNT=0x0A00 ^
   /D_CRT_SECURE_NO_WARNINGS ^
   /Fobin\ ^
   /Fe:bin\fstats.exe ^
   src\main.cpp ^
   src\Config.cpp ^
   src\FileAnalyzer.cpp ^
   src\DirectoryScanner.cpp ^
   src\StatisticsAggregator.cpp ^
   src\ReportGenerator.cpp

if %errorlevel% neq 0 (
    echo.
    echo ERROR: Compilation failed!
    echo Trying alternative compilation method...
    echo.
    
    REM Try compiling each file separately
    echo Compiling individual files...
    cl /EHsc /std:c++17 /I".\include" /c src\main.cpp /Fobin\main.obj
    cl /EHsc /std:c++17 /I".\include" /c src\Config.cpp /Fobin\Config.obj
    cl /EHsc /std:c++17 /I".\include" /c src\FileAnalyzer.cpp /Fobin\FileAnalyzer.obj
    cl /EHsc /std:c++17 /I".\include" /c src\DirectoryScanner.cpp /Fobin\DirectoryScanner.obj
    cl /EHsc /std:c++17 /I".\include" /c src\StatisticsAggregator.cpp /Fobin\StatisticsAggregator.obj
    cl /EHsc /std:c++17 /I".\include" /c src\ReportGenerator.cpp /Fobin\ReportGenerator.obj
    
    echo Linking...
    link /OUT:bin\fstats.exe ^
         bin\main.obj ^
         bin\Config.obj ^
         bin\FileAnalyzer.obj ^
         bin\DirectoryScanner.obj ^
         bin\StatisticsAggregator.obj ^
         bin\ReportGenerator.obj
)

if %errorlevel% equ 0 (
    echo.
    echo ========================================
    echo COMPILATION SUCCESSFUL!
    echo ========================================
    echo.
    echo Executable created: bin\fstats.exe
    echo.
    echo Test the program:
    echo   bin\fstats.exe --help
    echo   bin\fstats.exe "C:\Users"
    echo.
    
    REM Quick test
    echo Running quick test...
    echo.
    bin\fstats.exe . --depth 1
    echo.
    
    echo.
    echo Additional options:
    echo   compile_debug.bat   - Build debug version
    echo   test_runner.bat     - Run comprehensive tests
    echo.
    
) else (
    echo.
    echo ========================================
    echo COMPILATION FAILED!
    echo ========================================
    echo.
    echo Common issues:
    echo 1. Run in "Developer Command Prompt for VS 2022"
    echo 2. Check all source files exist in src\ folder
    echo 3. Ensure include\ folder contains all headers
    echo.
    echo File structure should be:
    echo   FileStatsAnalyzer\include\*.h
    echo   FileStatsAnalyzer\src\*.cpp
    echo.
)

REM Show file verification
echo.
echo Verifying files...
echo.
dir src\*.cpp /b
echo.
dir include\*.h /b

pause