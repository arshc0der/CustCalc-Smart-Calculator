#!/bin/sh
# 1) project sanity check  2) numerical regression tests (only a C++17 compiler is needed, no Qt)
cd "$(dirname "$0")/.." && python3 tests/check_project.py && g++ -std=c++17 -O1 -I pro tests/test_core.cpp pro/expr.cpp -o /tmp/custcalc_tests && /tmp/custcalc_tests
