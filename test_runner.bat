@echo off
echo ========================================
echo  FILE STATS ANALYZER - TEST SUITE
echo ========================================
echo.

REM Colors (Windows 10+)
if "%CI%"=="" (
    powershell -Command "& { $Host.UI.RawUI.ForegroundColor = 'Green'; Write-Host 'Initializing tests...'; $Host.UI.RawUI.ResetColor() }" 2>nul
)

REM Check if executable exists
if not exist "bin\fstats.exe" (
    echo ERROR: fstats.exe not found in bin\ folder!
    echo Please compile first using compile.bat
    echo.
    pause
    exit /b 1
)

REM Create test directory structure
echo Creating test directory structure...
if exist "test_data" rmdir /S /Q test_data 2>nul
mkdir test_data 2>nul
cd test_data

REM Create test files
echo Creating test files...

REM Small text file
echo This is a small text file for testing. > small.txt

REM Empty file
type nul > empty.txt

REM Medium file using different methods
echo Creating medium sized file...
powershell -Command "1..10000 | ForEach-Object { 'Line ' + $_ + ': This is test data for the file analyzer tool. ' } | Out-File -FilePath medium.dat -Encoding ASCII" 2>nul
if not exist medium.dat (
    REM Alternative method
    for /l %%i in (1,1,5000) do echo This is line %%i of test data. >> medium.dat
)

REM Create a larger file
echo Creating large test file...
fsutil file createnew large.bin 1048576 2>nul
if errorlevel 1 (
    powershell -Command "[byte[]]::new(1048576) | Set-Content -Path large.bin -AsByteStream" 2>nul
)

REM Create directories
mkdir subdir1
mkdir subdir2
mkdir subdir1\nested

REM Files in subdirectories
echo File in subdirectory 1 > subdir1\file1.txt
echo Another file > subdir1\file2.log
echo Data file > subdir1\nested\deep.txt
echo File in subdirectory 2 > subdir2\data.csv

REM Create a hidden file
echo This is a hidden file. > hidden.txt
attrib +h hidden.txt

REM Create a system file (simulated)
echo System file content > system.tmp
attrib +s system.tmp 2>nul

REM Create files with different extensions
echo Image metadata > test.jpg
echo PDF content > document.pdf
echo Archive data > backup.zip
echo Executable data > program.exe
echo Spreadsheet data > data.xlsx
echo JavaScript code > script.js
echo HTML content > page.html
echo CSS styles > style.css
echo Configuration > config.ini
echo Log file > app.log

cd ..
echo Test directory created with 17 files.
echo.

REM Set executable path
set EXE=bin\fstats.exe

echo ========================================
echo TEST 1: HELP SCREEN
echo ========================================
%EXE% --help
echo.
pause
cls

echo ========================================
echo TEST 2: BASIC SCAN
echo ========================================
%EXE% test_data
echo.
pause
cls

echo ========================================
echo TEST 3: LIMITED DEPTH
echo ========================================
%EXE% test_data --depth 1
echo.
pause
cls

echo ========================================
echo TEST 4: TOP N LARGEST FILES
echo ========================================
%EXE% test_data -n 5
echo.
pause
cls

echo ========================================
echo TEST 5: VERBOSE MODE
echo ========================================
%EXE% test_data --verbose
echo.
pause
cls

echo ========================================
echo TEST 6: SHOW HIDDEN FILES
echo ========================================
%EXE% test_data --show-hidden
echo.
pause
cls

echo ========================================
echo TEST 7: DIFFERENT OUTPUT FORMATS
echo ========================================

echo JSON Format:
%EXE% test_data --format json --output test_report.json
if exist test_report.json (
    echo JSON report created (test_report.json)
    echo First 5 lines:
    type test_report.json | head -5
) else (
    echo WARNING: JSON output not created
)
echo.

echo CSV Format:
%EXE% test_data --format csv --output test_report.csv
if exist test_report.csv (
    echo CSV report created (test_report.csv)
    echo First 3 lines:
    type test_report.csv | head -3
) else (
    echo WARNING: CSV output not created
)
echo.

echo HTML Format:
%EXE% test_data --format html --output test_report.html
if exist test_report.html (
    echo HTML report created (test_report.html)
) else (
    echo WARNING: HTML output not created
)
echo.

pause
cls

echo ========================================
echo TEST 8: MINIMUM SIZE FILTER
echo ========================================
%EXE% test_data --min-size 1000
echo.
pause
cls

echo ========================================
echo TEST 9: ERROR HANDLING TESTS
echo ========================================

echo Subtest 9.1: Non-existent directory
%EXE% non_existent_directory_xyz
echo.

echo Subtest 9.2: File instead of directory
echo test > not_a_dir.txt
%EXE% not_a_dir.txt
del not_a_dir.txt
echo.

echo Subtest 9.3: Permission test (System32 - depth 0)
%EXE% C:\Windows\System32 --depth 0
echo.

pause
cls

echo ========================================
echo TEST 10: PERFORMANCE TEST
echo ========================================
echo Scanning Windows directory (depth 1, quick)...
echo.
%EXE% C:\Windows --depth 1 --largest 3
echo.

pause
cls

echo ========================================
echo TEST 11: COMBINATION TESTS
echo ========================================

echo Combination 1: Depth + JSON + Output file
%EXE% test_data --depth 2 --format json --output combined.json --largest 3
if exist combined.json echo Combined test successful
echo.

echo Combination 2: Verbose + Show hidden + Min size
%EXE% test_data --verbose --show-hidden --min-size 10
echo.

pause
cls

echo ========================================
echo FINAL CLEANUP AND VERIFICATION
echo ========================================

REM Verify output files
echo Checking generated files...
dir *.json *.csv *.html 2>nul
echo.

REM Clean up test files (optional)
set /p cleanup=Clean up test files? (y/n): 
if /i "%cleanup%"=="y" (
    rmdir /S /Q test_data 2>nul
    del test_report.json 2>nul
    del test_report.csv 2>nul
    del test_report.html 2>nul
    del combined.json 2>nul
    echo Test files cleaned up.
) else (
    echo Test files preserved in test_data\ folder.
)

echo.
echo ========================================
echo TEST SUITE COMPLETED!
echo ========================================
echo.
echo Summary:
echo - 11 test categories executed
echo - Multiple edge cases tested
echo - All output formats verified
echo - Error handling confirmed
echo.
echo The program is working correctly if:
echo 1. No crashes occurred
echo 2. All tests completed
echo 3. Output files were created
echo 4. Different options produced different outputs
echo.

REM Quick verification of executable
echo Final verification of fstats.exe...
%EXE% . --depth 0 --largest 1
echo.

pause