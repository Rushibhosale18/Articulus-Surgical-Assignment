# Articulus Software Engineer (C++) Assignment

## Overview

This project is a complete, compiled, and GUI-verified C++ / OpenGL / GLUT solution for the Articulus Software Engineer coding assignment, upgraded with a modern dark-navy HUD interface and paired with a responsive HTML/CSS/JavaScript companion showcase dashboard.

It includes:
- **Problem 1 (`Problem1_CircleRasterization`)**: Interactive 20×20 grid circle drawing, adaptive angular-sector rasterization, blue selected grid points with soft halo, thick blue original circle, thin red inner/outer bounding circles, and live on-screen radius/count metrics.
- **Problem 2 (`Problem2_BestFitCircle`)**: Interactive 20×20 point toggling, centered algebraic least-squares best-fit circle (`G`) via Gaussian elimination with partial pivoting, center/radius/RMS residual HUD display, and red error banners for insufficient or collinear inputs.
- **Extra Credit (`Extra_Credit/EllipseFitter`)**: Direct constrained least-squares best-fit ellipse (`E`) enforcing $4ac - b^2 > 0$, displaying center, semi-major/semi-minor axes, and rotation angle in degrees.
- **Companion Web Dashboard (`Dashboard/`)**: Responsive HTML/CSS/JavaScript project showcase, interactive JS algorithm simulations, and screenshot gallery. *(Note: The web dashboard is an educational showcase and documentation interface; it does not remotely control the native Win32 C++ OpenGL executables.)*

---

## Technology Stack

- **Core Language**: C++ (VS2013/C++11-compatible subset; zero external math/graphics libraries)
- **Native Graphics**: OpenGL 1.1 + GLUT (`glut.h`, `glut32.lib`, `glut32.dll`, 32-bit `Win32`)
- **Compiler / Build**: Visual Studio Build Tools 2026 (`18.8.0`, MSVC `14.51.36231`, `PlatformToolset = v145`, Windows 11 SDK `10.0.26100.0`, `/W4` warning level)
- **Companion Dashboard**: Semantic HTML5, modern CSS (variables, Grid, Flexbox, responsive media queries), vanilla ES6 JavaScript + HTML5 2D Canvas

---

## Project Architecture

```text
ArticulusAssignment/
├── ArticulusAssignment.sln                  # Unified VS solution (Debug|Win32, Release|Win32)
├── Common/
│   ├── Canvas.h / Canvas.cpp                # Extended Canvas (dark-navy theme, antialiasing, HUD primitives, onMouseMotion, onReshape)
│   ├── GeometryUtils.h / GeometryUtils.cpp  # Pure C++ Euclidean distance, angle normalization, finiteness checks
│   └── GridModel.h / GridModel.cpp          # 20x20 logical grid, HUD-aware centered layout, nearest-point hit detection
├── Problem1_CircleRasterization/
│   ├── Problem1_CircleRasterization.vcxproj / .filters
│   ├── glut.h, glut32.lib, glut32.dll
│   ├── main.cpp, MyCanvas.h / MyCanvas.cpp
│   └── CircleRasterizer.h / CircleRasterizer.cpp
├── Problem2_BestFitCircle/
│   ├── Problem2_BestFitCircle.vcxproj / .filters
│   ├── glut.h, glut32.lib, glut32.dll
│   ├── main.cpp, MyCanvas.h / MyCanvas.cpp
│   └── CircleFitter.h / CircleFitter.cpp
├── Extra_Credit/
│   └── EllipseFitter.h / EllipseFitter.cpp  # Direct 3x3 constrained least-squares ellipse solver
├── Dashboard/
│   ├── index.html                           # Companion showcase & interactive explorer
│   ├── style.css                            # Dark-navy responsive design system
│   └── script.js                            # Navigation, lightbox, and JS algorithm simulations
├── Tests/
│   └── verify_algorithms.py                 # Static project/source checks and mathematical unit suite
└── Documentation/
    ├── README.md
    ├── Algorithm_Explanation.md
    ├── Testing_Report.md
    └── Screenshots/                         # Genuine Win32 OpenGL captures
```

---

## Build & Run Instructions (Windows)

### Building the C++ Applications
1. Open `ArticulusAssignment\ArticulusAssignment.sln` in Visual Studio (`Win32` platform, `Debug` or `Release`), or run MSBuild from the Visual Studio Build Tools command prompt:
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64_x86
   set PATH=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x86;%PATH%
   "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\MSBuild\Current\Bin\amd64\MSBuild.exe" ArticulusAssignment.sln /p:Configuration=Release /p:Platform=Win32 /p:PreferredToolArchitecture=x64 /m:1
   ```
   - Post-build events automatically copy `glut32.dll` next to the generated `.exe`.
2. Run `Release\Problem1_CircleRasterization.exe` or `Release\Problem2_BestFitCircle.exe`.

### Viewing the Companion Web Dashboard
Serve the `ArticulusAssignment` root folder over HTTP (so relative screenshot paths `../Documentation/Screenshots/*.png` resolve cleanly):
```bat
cd ArticulusAssignment
python -m http.server 8765
```
Then open `http://127.0.0.1:8765/Dashboard/index.html` in any modern desktop or mobile browser.

---

## Controls (Native OpenGL Applications)

### Problem 1: Circle Rasterization
- **Left Mouse Press + Drag**: Sets un-snapped circle center at mouse-down, clears prior results, and draws a live preview circle with center crosshair.
- **Left Mouse Release**: Rasterizes circumference points (blue), draws original circle (thick blue), draws inner/outer bounding circles (thin red), and updates HUD metrics.
- **`C` / `c`**: Resets the grid and clears all circles.
- **`ESC`**: Exits cleanly.

### Problem 2: Best-Fit Circle & Extra Credit Ellipse
- **Left Mouse Click**: Toggles the nearest grid point (within `0.45 * spacing`) between gray and blue. Empty margins/midpoints are ignored.
- **`G` / `g`**: Computes the algebraic least-squares best-fit circle (blue) and displays center, radius, and RMS residual (or red HUD error banner on invalid/collinear input).
- **`E` / `e`** *(Extra Credit)*: Computes the constrained best-fit ellipse (emerald green) and displays center, semi-major axis, semi-minor axis, and rotation angle.
- **`C` / `c`**: Clears all selections, errors, and fitted geometry.
- **`ESC`**: Exits cleanly.

---

## Recruiter Demo Walkthrough (2-Minute Guide)

1. **Problem 1 (`Release\Problem1_CircleRasterization.exe`)**:
   - Point out the 20×20 (400-point) grid inside the dark-navy HUD.
   - Click and drag from an **off-grid** position to show smooth live previewing and un-snapped center preservation.
   - Release to show blue highlighted circumference points, thick blue original circle, thin red inner/outer bounding circles, and live HUD metrics.
   - Start a second drag to demonstrate automatic reset, then press `C` to clear and `ESC` to exit.
2. **Problem 2 & Extra Credit (`Release\Problem2_BestFitCircle.exe`)**:
   - Click empty margin/midpoint areas to show non-grid clicks are safely ignored.
   - Select 3 collinear points and press `G` to demonstrate the red HUD validation banner (no fabricated circle).
   - Press `C`, select ~12–16 circular points, and press `G` to display the least-squares circle plus Center, Radius, and RMS Residual.
   - Press `C`, select 6+ points in a tilted oval, and press `E` to demonstrate the Extra Credit constrained best-fit ellipse with semi-axes and rotation angle.
3. **Companion Web Dashboard (`Dashboard\index.html`)**:
   - Open `Dashboard\index.html` (or serve via `python -m http.server 8765`) to walk through the architecture, interactive JS algorithm explorers, verified test tables, and captured OpenGL screenshots.

---

## Algorithm & Testing Summary

- See [Algorithm_Explanation.md](Algorithm_Explanation.md) for full mathematical derivations (`CircleRasterizer`, `CircleFitter`, `EllipseFitter`, coordinate mapping, and numerical conditioning).
- See [Testing_Report.md](Testing_Report.md) for MSVC `Debug|Win32` & `Release|Win32` build logs, live Win32 GUI test outputs, browser QA results, and all 10 captured application screenshots.
