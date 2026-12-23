#!/usr/bin/env bash
# 借还、台账、文件、统计与全流程测试；在仓库根目录运行
set -u

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root" || exit 1

CXX="${CXX:-g++}"
CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Iinclude"
SRC="src/common.cpp src/inventory.cpp src/loans.cpp src/storage.cpp src/reports.cpp"
TESTS="test_loans test_inventory test_storage test_reports test_flow"

fail=0
for t in $TESTS; do
    echo "== $t =="
    if ! $CXX $CXXFLAGS $SRC tests/$t.cpp -o tests/$t.exe; then
        echo "编译失败：$t"
        fail=1
        continue
    fi
    ./tests/$t.exe || fail=1
    rm -f tests/$t.exe
done
[ $fail -eq 0 ] && echo "全部测试通过" || echo "有测试失败"
exit $fail
