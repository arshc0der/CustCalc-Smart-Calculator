#!/usr/bin/env python3
"""Project sanity checks that catch build problems on case-insensitive file systems (Windows, macOS).
Run:  python tests/check_project.py"""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STD = set("""version array atomic bit bitset charconv chrono codecvt compare complex concepts condition_variable coroutine deque exception execution expected filesystem
format forward_list fstream functional future generator initializer_list iomanip ios iosfwd iostream istream iterator latch limits list locale map mdspan memory memory_resource
mutex new numbers numeric optional ostream print queue random ranges ratio regex scoped_allocator semaphore set shared_mutex source_location span spanstream sstream stack stacktrace
stdexcept stdfloat stop_token streambuf string string_view strstream syncstream system_error thread tuple type_traits typeindex typeinfo unordered_map unordered_set utility valarray variant vector
assert ctype errno fenv float inttypes iso646 limits locale math setjmp signal stdarg stdbool stddef stdint stdio stdlib string time uchar wchar wctype""".split())
problems = []
for d, _, files in os.walk(ROOT):
    for f in files:
        if "." not in f and f.lower() in STD:
            problems.append(f"file '{os.path.relpath(os.path.join(d, f), ROOT)}' is named like the standard header <{f.lower()}> and will shadow it on Windows/macOS")
incdirs = [ROOT, os.path.join(ROOT, "pro")]
for d, _, files in os.walk(ROOT):
    for f in files:
        if f.endswith((".cpp", ".h")):
            for inc in re.findall(r'#include "([^"]+)"', open(os.path.join(d, f), encoding="utf-8").read()):
                if inc.startswith("ui_"): continue
                cands = [os.path.join(x, inc) for x in [d] + incdirs]
                ok = any(os.path.exists(c) and os.path.basename(c) in os.listdir(os.path.dirname(c)) for c in cands)   # exact-case match
                if not ok: problems.append(f"{os.path.relpath(os.path.join(d, f), ROOT)} includes \"{inc}\" which was not found (check the letter case)")
hdr_text = open(os.path.join(ROOT, "pro", "prowindow.h"), encoding="utf-8").read()
names = re.findall(r'[\*&\s]([A-Za-z]\w*_)\s*(?:=[^;,]*)?(?=[;,])', hdr_text)          # member declarations such as  QWidget *x_ = nullptr;  bool a_ = false, b_ = true;
for n in sorted({x for x in names if names.count(x) > 1}):
    problems.append(f"pro/prowindow.h declares the member '{n}' more than once")
q = open(os.path.join(ROOT, "resources.qrc"), encoding="utf-8").read()
for f in re.findall(r"<file[^>]*>([^<]+)</file>", q):
    if not os.path.exists(os.path.join(ROOT, f)): problems.append(f"resources.qrc lists missing file {f}")
pro = open(os.path.join(ROOT, "CustCalc.pro"), encoding="utf-8").read()
for f in re.findall(r"^\s*([\w/\.]+\.(?:cpp|h|ui))", pro, re.M):
    if not os.path.exists(os.path.join(ROOT, f)): problems.append(f"CustCalc.pro lists missing file {f}")
print("\n".join("PROBLEM: " + p for p in problems) if problems else "project check OK")
sys.exit(1 if problems else 0)
