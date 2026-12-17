<div align="center">

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-art/app-tile-300.png" alt="CustCalc logo" width="140" />

# CustCalc

**Calculate. Graph. Analyse.**

A free, open-source, offline desktop toolkit with 200+ calculators, 2D and 3D graphing, statistics, a math lab, finance tools and a whiteboard. Built with Qt and C++.

[![Release](https://img.shields.io/github/v/release/arshc0der/CustCalc-Smart-Calculator?style=for-the-badge&color=2563eb&label=release)](https://github.com/arshc0der/CustCalc-Smart-Calculator/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/arshc0der/CustCalc-Smart-Calculator/total?style=for-the-badge&color=0ea5e9)](https://github.com/arshc0der/CustCalc-Smart-Calculator/releases)
[![License: MIT](https://img.shields.io/github/license/arshc0der/CustCalc-Smart-Calculator?style=for-the-badge&color=16a34a)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078d4?style=for-the-badge)](#system-requirements)
[![Built with Qt](https://img.shields.io/badge/built%20with-Qt%20%2B%20C%2B%2B17-41cd52?style=for-the-badge)](#build-from-source)

[![Stars](https://img.shields.io/github/stars/arshc0der/CustCalc-Smart-Calculator?style=flat-square)](https://github.com/arshc0der/CustCalc-Smart-Calculator/stargazers)
[![Forks](https://img.shields.io/github/forks/arshc0der/CustCalc-Smart-Calculator?style=flat-square)](https://github.com/arshc0der/CustCalc-Smart-Calculator/network/members)
[![Issues](https://img.shields.io/github/issues/arshc0der/CustCalc-Smart-Calculator?style=flat-square)](https://github.com/arshc0der/CustCalc-Smart-Calculator/issues)
[![Last commit](https://img.shields.io/github/last-commit/arshc0der/CustCalc-Smart-Calculator?style=flat-square)](https://github.com/arshc0der/CustCalc-Smart-Calculator/commits/main)
[![Tests](https://img.shields.io/badge/automated%20checks-807-success?style=flat-square)](#testing)

[**Download**](https://github.com/arshc0der/CustCalc-Smart-Calculator/releases/latest) &nbsp;|&nbsp; [Features](#features) &nbsp;|&nbsp; [Screenshots](#screenshots) &nbsp;|&nbsp; [Build](#build-from-source) &nbsp;|&nbsp; [Contributing](#contributing)

<br />

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/CustCalc-trailer-thumbnail-1920x1080.png" alt="CustCalc - Calculate. Graph. Analyse." width="92%" />

</div>

---

## Table of contents

- [Overview](#overview)
- [Download](#download)
- [Screenshots](#screenshots)
- [Features](#features)
- [Keyboard shortcuts](#keyboard-shortcuts)
- [System requirements](#system-requirements)
- [Build from source](#build-from-source)
- [Testing](#testing)
- [Project structure](#project-structure)
- [Troubleshooting](#troubleshooting)
- [Roadmap](#roadmap)
- [Contributing](#contributing)
- [Privacy](#privacy)
- [License](#license)
- [Star history](#star-history)

---

## Overview

CustCalc replaces a pile of separate tools with one fast, native desktop application. Type a plain-English question into the search bar, open any of more than 200 calculators, plot an equation in 2D or 3D, run a statistical test, or sketch an explanation on the whiteboard, all without an account, a subscription or an internet connection.

| | |
|---|---|
| **Offline first** | Everything runs on your computer. No sign-in, no tracking, no data leaves the device. |
| **Open source** | MIT licensed. Read it, fork it, extend it. |
| **Native and fast** | Written in C++ with Qt. Light and dark themes, smooth animations, responsive layout. |
| **Tested** | The numerical engine is covered by 807 automated checks against independently computed references. |

---

## Download

Get the latest build from the [Releases page](https://github.com/arshc0der/CustCalc-Smart-Calculator/releases/latest).

| Package | File | Best for |
|---|---|---|
| Installer | `CustCalc_4.1.2_WIN_SETUP.exe` | Most users. Start menu entry, optional desktop shortcut, clean uninstall. |
| Portable | `CustCalc_4.1.2_WIN_NOSETUP.zip` | No installation. Extract the archive and run `CustCalc.exe`. |

Verify your download against the SHA-256 checksums published with each release.

---

## Screenshots

<div align="center">

**Home**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/01-home.png" alt="CustCalc home screen" width="92%" />

<br /><br />

**Dashboard**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/02-dashboard.png" alt="CustCalc dashboard" width="92%" />

<br /><br />

**2D graphing**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/03-graph-2d.png" alt="2D graph plotter" width="92%" />

<br /><br />

**3D surface**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/04-graph-3d-surface.png" alt="3D surface viewer" width="92%" />

<br /><br />

**3D wireframe**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/05-graph-3d-wireframe.png" alt="3D wireframe view" width="92%" />

<br /><br />

**Statistics**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/06-statistics.png" alt="Statistics tools" width="92%" />

<br /><br />

**Math Lab**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/07-math-lab.png" alt="Math Lab" width="92%" />

<br /><br />

**Finance**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/08-finance.png" alt="Finance calculators" width="92%" />

<br /><br />

**Whiteboard**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/09-whiteboard.png" alt="Whiteboard" width="92%" />

<br /><br />

**Calculator Hub**

<img src="https://raw.githubusercontent.com/arshc0der/CustCalc-Smart-Calculator/refs/heads/main/store-assets/store-screenshots/screenshots/10-calculator-hub.png" alt="Calculator Hub" width="92%" />

</div>

---

## Features

### Calculator and expression engine
- Basic, Scientific, Engineering (physics constants) and Statistical modes
- Step-by-step trace that shows how every result was reached
- Memory keys (MC, MR, M+, M-) plus `ans` and `mem` variables
- History with search, copy result, and export as Markdown
- Spotlight-style search (`Ctrl+K`) that opens any tool and solves maths typed in plain words
- Copy results as LaTeX

### Graphing
- Up to four colored 2D equations at once, with pan, zoom and an animated parameter
- Polar and parametric modes, root detection, live coordinate read-out, PNG export
- Lit 3D surface viewer (OpenGL, 64x64 mesh) with rotate, zoom and auto-rotate
- Automatic software 3D wireframe fallback when OpenGL is unavailable

### Calculator Hub
- 200+ calculators in 10 categories: Math, Geometry, Finance, Health, Physics, Electrical, Mechanical, Chemistry, Statistics and Programmer
- Search, favourites, and live pictures for geometry, projectile, quadratic, BMI, loan and compound-interest calculators
- What-if sensitivity chart on every calculator
- Add your own calculator with a single line in `pro/catalog.h`

### Statistics and Science Lab
- Summary statistics, quartiles, IQR, variance, skewness, histogram, regression with r and R2
- Normal, binomial and Poisson distributions
- t-tests, z-test, F-test, one-way ANOVA, chi-square, Mann-Whitney U, Wilcoxon signed-rank, correlation test, bootstrap confidence intervals, outlier detection
- Root finder, limits, interpolation, ODE solver (RK4), Monte Carlo integration, complex numbers, molecular weight, equation balancer, stoichiometry

### Math Lab
- Vectors (dot, cross, angle), matrices (determinant, inverse, transpose, product, LU decomposition, eigenvalues)
- Linear system solver, multiple regression, polynomial roots and curve fit
- Numerical derivative and integral, exact Taylor series

### Finance
- Loan EMI with amortization schedule, compound interest and SIP, tax and GST, progressive tax slabs
- NPV, IRR and XIRR, inflation and purchasing power, savings goal, loan comparison, break-even

### Whiteboard for teachers and creators
- Pen, highlighter, eraser, shapes, arrows and text in 8 colors
- White, grid, blackboard and dark backgrounds, undo and redo
- Insert the current graph, export PNG, save projects with notes

### Data Sheet
- 200 x 26 spreadsheet-style grid with formula bar and cell references
- CSV import and export, sort, clean, remove duplicates
- 7 chart types: line, area, bar, scatter, histogram, pie and box plot

### Developer and programmer tools
- Binary, octal, decimal and hex, bitwise operations, integer widths 8 to 64 bit
- IEEE-754 float32 and float64 visualiser
- Regex tester, hashing (MD5, SHA-1, SHA-256, CRC-32), Base64 and URL encoding, Unix timestamps, color converter, chmod calculator

### Unit converter
- 18 categories including temperature, pressure, power, force, torque, density, frequency and cooking
- An "every unit at once" table and precision control

### Productivity
- Customizable dashboard with calculator, graph, loan, statistics, notes, stopwatch, checklist and clock widgets
- PDF report export (history, steps, statistics, graph, notes, whiteboard)
- Backup, sync folder (Dropbox, OneDrive, iCloud, Google Drive) and optional WebDAV; no account needed
- System, Light and Dark appearance, 5 accent colors, resizable and responsive layout
- Offline plain-English assistant; optional online tutor using your own API key

---

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| `Ctrl+K` | Open search and command palette |
| `Ctrl+1` ... `Ctrl+9` | Jump to a tab |
| `F1` | Open the shortcut guide |
| `Enter` | Plot the equation in the Graph page |

---

## System requirements

| | Minimum |
|---|---|
| Operating system | Windows 10 or Windows 11 (64-bit) |
| Graphics | OpenGL-capable GPU recommended; software rendering is used automatically if unavailable |
| Disk space | Under 100 MB |
| Network | Not required (only for optional online features) |

---

## Build from source

**Requirements:** Qt 5.15+ or Qt 6 with the **Svg**, **Network** and **OpenGL Widgets** modules, and a C++17 compiler.

```bash
git clone https://github.com/arshc0der/CustCalc-Smart-Calculator.git
cd CustCalc-Smart-Calculator
qmake CustCalc.pro
make            # or mingw32-make / nmake on Windows
```

Or open `CustCalc.pro` in Qt Creator and press Run. MSVC builds use `/utf-8`, which is already set in the project file.

---

## Testing

The numerical cores are Qt-free, so the test suite needs only a C++17 compiler.

```bash
./tests/run_tests.sh      # builds and runs 807 numerical checks
python tests/check_project.py   # project consistency checks
```

---

## Project structure

```
CustCalc-Smart-Calculator/
  main.cpp              Application entry point
  custcalc.*            Classic calculator and unit converter window
  settingsdashboard.*   Settings dashboard
  pro/
    prowindow.*         Main shell, navigation, pages
    prowidgets.*        Plotter, charts and custom widgets
    glsurface.*         OpenGL 3D surface
    expr.*              Expression engine with step trace
    catalog.h           Calculator Hub catalogue
    stats.h numerics.h chem.h latex.h devtools.h sync.h
  resources/            Icons, brand assets, SVG tiles
  tests/                Numerical tests and project checks
  CustCalc.pro          qmake project file
```

---

## Troubleshooting

**The 3D view is blank or fails to start.**
CustCalc switches to the software 3D view automatically. To force software rendering for the whole app, set the environment variable `QT_OPENGL=software` before starting it.

**Windows SmartScreen shows a warning.**
The application is not yet code-signed. Choose "More info", then "Run anyway", after verifying the checksum.

**Equation from an image does nothing.**
The OCR feature needs the `tesseract` program installed and available on your PATH.

---

## Roadmap

- [ ] Draggable and rotatable 3D vectors, matrix-transform visuals
- [ ] Live currency rates
- [ ] Symbolic algebra solver
- [ ] Live camera capture
- [ ] Expanded electrical, mechanical and chemistry formula packs
- [ ] Continuous integration builds

See [CHANGELOG.md](CHANGELOG.md) for what has shipped.

---

## Contributing

Contributions are welcome.

1. Fork the repository and create a branch: `git checkout -b feature/my-change`
2. Make your change and run `./tests/run_tests.sh`
3. Commit with a clear message and open a pull request

Good first contributions: a new calculator (one line in `pro/catalog.h` plus its formula), translations, bug reports with a screenshot, and documentation.

Found a bug or have an idea? [Open an issue](https://github.com/arshc0der/CustCalc-Smart-Calculator/issues/new).

<a href="https://github.com/arshc0der/CustCalc-Smart-Calculator/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=arshc0der/CustCalc-Smart-Calculator" alt="Contributors" />
</a>

---

## Privacy

CustCalc does not collect, store or share personal data. Everything runs on your device, and preferences are stored locally. Read the full [Privacy Policy](privacy-policy.md).

---

## License

Released under the [MIT License](LICENSE).

---

## Star history

<a href="https://star-history.com/#arshc0der/CustCalc-Smart-Calculator&Date">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/svg?repos=arshc0der/CustCalc-Smart-Calculator&type=Date&theme=dark" />
    <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/svg?repos=arshc0der/CustCalc-Smart-Calculator&type=Date" />
    <img alt="Star history chart" src="https://api.star-history.com/svg?repos=arshc0der/CustCalc-Smart-Calculator&type=Date" width="85%" />
  </picture>
</a>

<div align="center">

If CustCalc is useful to you, please consider giving it a star.

[![Star on GitHub](https://img.shields.io/github/stars/arshc0der/CustCalc-Smart-Calculator?style=social)](https://github.com/arshc0der/CustCalc-Smart-Calculator)

Made by [arshc0der](https://github.com/arshc0der)

</div>
