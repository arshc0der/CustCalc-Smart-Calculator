# Changelog

## 4.0.1
- Fixed: the project did not build on Windows. A text file named `VERSION` in the project folder shadowed the C++ standard header `<version>` (file names are not case-sensitive there). The file is gone; the version now lives only in `CustCalc.pro`. `tests/check_project.py` now fails if any file is named like a standard header, and also checks includes (exact letter case), `resources.qrc` and `CustCalc.pro`.

## 4.0.0
- Fixed: the OpenGL 3D surface was blank on some graphics drivers (the shader used mat3(mat4), which needs GLSL 1.20; shaders without a #version line are treated as 1.10). It now uses a normal-matrix uniform, shows a clear message if OpenGL cannot start, and switches to the software 3D view automatically.
- Fixed: sideways scrolling on every page. Pages now scroll vertically only, text wraps, and multi-column pages stack earlier (Calculator below 1250 px, Programmer below 1300 px, Data Sheet below 1050 px).
- Calculator: toolbar buttons wrap onto several lines; Step by step and History are no longer cut off.
- Graph: controls re-flow to the window width; tabs open on the 2D plot; the 3D equation box is full width.
- Statistics: one tile page with every statistics tool (summary, normal, t-test, binomial, Poisson, regression, correlation, z-test, F-test, ANOVA, chi-square, Mann-Whitney, Wilcoxon, bootstrap, outliers).
- Programmer: cards, wrapped output, vertical scrolling.
- Unit converter: Force, Torque, Density, Frequency, Cooking, Typography, plus an "every unit at once" table and a digits control.
- Data Sheet: wrapping toolbar; the side panel moves below the grid on narrow windows.
- All pages: roomier padding. Version number shown in the title bar, status bar and About (Ctrl+K, then "About").

## 3.x
See README.md.
