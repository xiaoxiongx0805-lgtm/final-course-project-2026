@echo off
rem 在仓库根目录运行全部单元测试
setlocal
cd /d "%~dp0\.."
set CXXFLAGS=-std=c++17 -Wall -Wextra -Iinclude
set SRC=src\common.cpp src\inventory.cpp src\loans.cpp src\storage.cpp src\reports.cpp
set FAIL=0
for %%T in (test_loans test_inventory test_storage test_reports test_flow) do (
  echo == %%T ==
  g++ %CXXFLAGS% %SRC% tests\%%T.cpp -o tests\%%T.exe
  if errorlevel 1 ( set FAIL=1 ) else ( tests\%%T.exe || set FAIL=1 )
  if exist tests\%%T.exe del tests\%%T.exe
)
if "%FAIL%"=="0" (echo 全部测试通过) else (echo 有测试失败)
exit /b %FAIL%
