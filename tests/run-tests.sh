#!/usr/bin/env bash
# 借还模块自检：严格警告编译 + 运行单元测试
# 用法： tests/run-tests.sh
set -u

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root" || exit 1

CXX="${CXX:-g++}"
echo "[1/2] 编译"
if ! "$CXX" -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Iinclude \
        src/common.cpp src/loans.cpp tests/test_loans.cpp -o tests/test_loans.exe; then
    echo "编译失败"
    exit 1
fi

echo "[2/2] 运行单元测试"
./tests/test_loans.exe
code=$?
exit $code
