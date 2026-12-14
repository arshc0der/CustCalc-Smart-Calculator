# CustCalc Pro 4.0.1 (Qt C++)

Open-source universal calculator built on the original CustCalc (Qt/C++, MIT). The original window, history and unit converter are kept
and open from the **Classic + Units** entry in the new shell.

## Build
Needs Qt 5.15+ or Qt 6 with the **Svg** module, and a C++17 compiler.
```
qmake CustCalc.pro && make          # or open CustCalc.pro in Qt Creator and press Run
```
Windows (MSVC) builds use `/utf-8` (already set in the .pro).

## What is new
| Feature | Where |
|---|---|
| **Apple-inspired UI** (neutral grays, hairline separators, iOS-style coloured icon tiles, system accent colours Blue/Purple/Green/Pink/Orange, large titles, time-of-day greeting) and **Spotlight-style search (Ctrl+K)** that opens any tool or calculator and solves maths typed in plain words | `pro/prowindow.cpp` |
| ~~Soft UI~~ (replaced) (rounded surfaces, pastel-tinted backgrounds, soft shadows on cards), 5 switchable accent colours (Ocean, Violet, Mint, Coral, Amber), light + dark theme, resizable window | `pro/prowindow.cpp` |
| Expression engine with **step-by-step trace** (Qt-free, unit-tested) | `pro/expr.cpp` |
| Basic / Scientific / Engineering (physics constants) / Statistical modes | Calculator page |
| 2D plotter (pan, zoom, animated parameter `a`) and 3D surface viewer (rotate, zoom, auto-rotate) | `pro/prowidgets.cpp` |
| Finance: EMI/loan, compound interest + SIP, tax/GST | Finance page |
| Programmer: bin/oct/dec/hex, bitwise, memory sizes | Programmer page |
| Graph: up to 4 colored 2D equations plus a 3D surface; type the equation and press **Enter** to plot | Graph page |
| **Whiteboard for teachers/creators:** pen, highlighter, eraser, line, arrow, rectangle, ellipse, text, 8 colors, size, White/Grid/Blackboard/Dark backgrounds, undo/redo, insert current graph, export PNG, saved projects with notes | Whiteboard page |
| **Math Lab:** vector dot/cross/angle, matrix determinant/inverse/transpose, numerical derivative and integral | Math Lab page |
| **Home dashboard** with feature tiles and recent calculations; 10-tab IBM-style navigation; status bar | Home |
| **Data Sheet (research):** 200×26 Excel-style grid, formula bar, formulas (=SUM(A2:A9), cell refs, ranges, mean/stdev/…), import/export CSV (comma, semicolon or tab), sort, clean, remove duplicates, sample data; side inspector with 7 chart types (line, area, bar, scatter, histogram, pie, box plot), multi-series, per-column statistics, PNG export, included in PDF report | Data Sheet page |
| Collapsible sidebar (☰) | Header |
| **OpenGL 3D surface** (lit mesh, 64x64, GLSL 120, rotate/zoom/animate) plus the software wireframe as fallback | Graph page |
| **Calculator Hub:** 64 calculators in 10 categories (Math, Geometry, Finance, Health, Physics, Electrical, Mechanical, Chemistry, Statistics, Programmer) with search; add your own by adding one line to `pro/catalog.h` | Calculator Hub page |
| Ctrl+1 … Ctrl+9 jump between tabs | Everywhere |
| **Animations:** soft cross-fade between tabs, graphs draw themselves in, 3D surface grows up, charts rise, results count up, dashboard widgets pop in and collapse out | Everywhere |
| **What-if sensitivity chart on every calculator** (sweeps any input -50%..+50% and plots any output, auto-generated from the formulas) | Calculator Hub |
| Dashboard: 10 widget types (adds Hub calculator, Stopwatch, Checklist, Clock), Add several, Undo remove, Reset | Dashboard |
| **My Dashboard:** add/remove several widgets (calculator, graph, loan EMI, percentage, statistics, notes) on one screen; layout is remembered | Dashboard page |
| **PDF report export** (history, steps, statistics + chart, graph, notes, whiteboard) | Header button |
| **AI Assistant:** offline plain-English solver (percent, roots, mean, factorial…) and optional online AI tutor with your own API key (QtNetwork) | AI page |
| **Statistics:** n, sum, mean, median, mode, quartiles, IQR, variance, std dev/error, skewness, histogram, regression + r/R² scatter chart, normal distribution (z, pdf, cdf) | Statistics page |
| **Unit converter** (8 categories incl. temperature) | Unit Converter page |
| 24 SVG icons that recolor with the theme | `resources/pro/` |
| Equation from an image | OCR button; needs the `tesseract` program installed |
| PNG icons replaced by SVG | `resources/` |

## v3.0 changes (from the product review)
Theme/UX fixes: System/Light/Dark appearance (follows the OS), tile descriptions wrap instead of clipping, status bar shows angle mode / Ans / memory, classic window opens offset from the main window, friendly validation errors (incomplete expression, undefined, infinite), empty states in dashboard widgets, duplicate-widget confirmation, dashboard export/import (JSON).
New features: calculator memory (MC/MR/M+/M−) and `ans`/`mem` variables; graph root detection, live coordinate read-out, parameter slider, PNG export; t-tests (one-sample and Welch) with p-values; loan amortization schedule + principal/interest pie; programmer integer width (8-64 bit) and signed/unsigned views, bit grouping, IEEE-754 float32/float64 visualiser, kB vs KiB tables; AI results can be sent to the Calculator or plotted.
Tests: `tests/run_tests.sh` builds and runs 451 numerical checks (parser, statistics vs independently computed references, all 145 calculators) with only a C++17 compiler.

## v3.1: responsive layout + Finance
Every page now adapts to the window: multi-column pages stack vertically below 900 px, pages scroll instead of clipping, the sidebar collapses to icons below 1050 px, the header shortens, and the Home tiles, Dashboard cards and Finance cards re-flow to 1-4 columns.
Finance: SVG icon tiles you can click to show/hide several calculators at once (Loan EMI, Amortization schedule with pie, Compound + SIP, Tax/GST, NPV & IRR, Inflation & purchasing power).

## v3.2
Icons: every section now has SVG icons (Hub categories and calculators, Math Lab, Statistics, Programmer, AI, Converter, Calculator panels, Dashboard widgets).
New: Hub favourites (star a calculator, find it under "Favourites"), history search + Copy result, hash/encoding tool (MD5, SHA-1, SHA-256, Base64, URL), unit converter with 4 more categories (pressure, power, volume, angle) and a precision control, 3 more Finance calculators (Savings goal, Loan comparison, Break-even).

## v3.3: Science Lab
New tab with 11 cards: root finder (bisection + Newton), limits, Lagrange interpolation, ODE solver (RK4), Monte Carlo integration, complex numbers, molecular weight, chemical-equation balancer, one-way ANOVA, chi-square test, bootstrap confidence interval. 29 more Hub calculators (relativity, de Broglie, Bernoulli, Reynolds, Carnot, Coulomb, Nernst, power-factor correction, RLC impedance, beam reactions, pump power and more). The numerical cores (`pro/numerics.h`, `pro/chem.h`) are Qt-free and covered by `tests/run_tests.sh`.

## v3.4: one design for every tool page + smoother motion
Finance, Math Lab and Science Lab now share the same tile-and-card design: tap an icon tile to show or hide a tool, open several at once, cards fade and grow in/out, and the grid re-flows to the window. New tools: LU decomposition, linear system solver, multiple regression, correlation test (r, t, p), z-test, Copy as LaTeX, Export history as Markdown.

## v3.5
Developer Tools tab (regex tester, encode/decode, CRC-32/Adler-32/MD5/SHA-256, Unix timestamp and dates, colour converter, chmod calculator, text to binary). Math Lab: polynomial roots (complex too) and polynomial curve fit. Science Lab: Mann-Whitney U, F-test, outlier detector, stoichiometry (limiting reagent). Finance: XIRR, progressive tax slabs. Graph: polar and parametric modes. All numerical cores are Qt-free and covered by `tests/run_tests.sh` (628 checks).

## v3.6: visuals
Animated gradient banner on Home; live pictures inside the Calculator Hub for Circle, Rectangle, Triangle, Pythagoras, Sphere, Cylinder, Cone, Trapezoid (drawn to scale), Quadratic (parabola with roots), Projectile (trajectory), BMI (colour gauge), Loan EMI (principal/interest donut), Compound interest (growth curve). 30 more calculators (3 in each category).

## v3.7: Cloud & Backup (optional, no account)
Backup file (save / restore-and-merge), sync folder (Dropbox, OneDrive, iCloud, Google Drive, any synced folder; keeps the 5 newest copies and merges newer data from other computers; optional auto-sync every 5 minutes and on close) and WebDAV upload/download (Nextcloud, ownCloud). Project names from a backup are sanitised so a malicious backup cannot write outside the projects folder. The window size and last tab are remembered. Not tested against a real WebDAV server.

## v3.8
Math Lab: Taylor series (exact, via truncated power-series arithmetic: exp, sin, cos, tan, ln, log, sqrt, cbrt, powers, quotients with removable poles), eigenvalues (real and complex, up to 8x8), matrix product. Science Lab: Wilcoxon signed-rank test. First-run welcome tour and keyboard-shortcut guide (F1, also in Ctrl+K search). 807 automated checks.

## 4.0.1 (this release)
See `CHANGELOG.md`. If the 3D (OpenGL) tab cannot start on your graphics driver, the app says so and switches to the software 3D view automatically. To force software rendering for the whole app, set the environment variable `QT_OPENGL=software` before starting it.
Build: open `CustCalc.pro` in Qt Creator (Qt 5.15+ or Qt 6 with the Svg, Network and OpenGL Widgets modules) and run. `tests/run_tests.sh` runs 807 numerical checks without Qt.

## Status / roadmap
The engine was compiled and tested with g++. The Qt UI code was written without a Qt toolchain available, so the first build may need small fixes.
Not built yet: draggable/rotatable 3D vectors and matrix-transform visuals, live camera capture, live currency rates, symbolic algebra solver, electrical/mechanical/chemistry formula packs, installer + CI.
