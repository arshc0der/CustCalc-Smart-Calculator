# CustCalc Pro (Qt C++)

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
| IBM Carbon-style UI (square blue buttons, flat inputs, Plex fonts), light + dark theme, resizable window | `pro/prowindow.cpp` |
| Expression engine with **step-by-step trace** (Qt-free, unit-tested) | `pro/expr.cpp` |
| Basic / Scientific / Engineering (physics constants) / Statistical modes | Calculator page |
| 2D plotter (pan, zoom, animated parameter `a`) and 3D surface viewer (rotate, zoom, auto-rotate) | `pro/prowidgets.cpp` |
| Finance: EMI/loan, compound interest + SIP, tax/GST | Finance page |
| Programmer: bin/oct/dec/hex, bitwise, memory sizes | Programmer page |
| Graph: up to 4 colored 2D equations plus a 3D surface; type the equation and press **Enter** to plot | Graph page |
| **Whiteboard for teachers/creators:** pen, highlighter, eraser, line, arrow, rectangle, ellipse, text, 8 colors, size, White/Grid/Blackboard/Dark backgrounds, undo/redo, insert current graph, export PNG, saved projects with notes | Whiteboard page |
| **Math Lab:** vector dot/cross/angle, matrix determinant/inverse/transpose, numerical derivative and integral | Math Lab page |
| **Home dashboard** with feature tiles and recent calculations; 10-tab IBM-style navigation; status bar | Home |
| **My Dashboard:** add/remove several widgets (calculator, graph, loan EMI, percentage, statistics, notes) on one screen; layout is remembered | Dashboard page |
| **PDF report export** (history, steps, statistics + chart, graph, notes, whiteboard) | Header button |
| **AI Assistant:** offline plain-English solver (percent, roots, mean, factorial…) and optional online AI tutor with your own API key (QtNetwork) | AI page |
| **Statistics:** n, sum, mean, median, mode, quartiles, IQR, variance, std dev/error, skewness, histogram, regression + r/R² scatter chart, normal distribution (z, pdf, cdf) | Statistics page |
| **Unit converter** (8 categories incl. temperature) | Unit Converter page |
| 24 SVG icons that recolor with the theme | `resources/pro/` |
| Equation from an image | OCR button; needs the `tesseract` program installed |
| PNG icons replaced by SVG | `resources/` |

## Status / roadmap
The engine was compiled and tested with g++. The Qt UI code was written without a Qt toolchain available, so the first build may need small fixes.
Not built yet: draggable/rotatable 3D vectors and matrix-transform visuals, live camera capture, live currency rates, symbolic algebra solver, electrical/mechanical/chemistry formula packs, installer + CI.
