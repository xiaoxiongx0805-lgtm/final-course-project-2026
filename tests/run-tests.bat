@echo off
rem 借还模块自检（Windows cmd）：编译 + 运行单元测试
setlocal
cd /d "%~dp0\.."
g++ -std=c++17 -Wall -Wextra -Iinclude src\common.cpp src\loans.cpp tests\test_loans.cpp -o tests\test_loans.exe
if errorlevel 1 exit /b 1
tests\test_loans.exe
exit /b %errorlevel%
