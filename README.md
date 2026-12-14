# Articulus C++ Software Engineer Assignment

A complete, compiled, and GUI-verified C++ / OpenGL / GLUT solution for the Articulus Software Engineer coding assignment, featuring a modern dark-navy OpenGL HUD, full mathematical derivations, automated test verification, and a responsive HTML/CSS/JavaScript companion showcase dashboard.

## Highlights

- **Problem 1 — Circle Rasterization** (`Problem1_CircleRasterization/`): Interactive 20×20 (400-point) grid, un-snapped click-drag center & live preview, adaptive angular-sector rasterization, glowing blue circumference points, thick blue original circle, thin red inner/outer bounding circles, and live HUD metrics.
- **Problem 2 — Best-Fit Circle** (`Problem2_BestFitCircle/`): Click-to-toggle 20×20 points, centered algebraic least-squares fitting (`G`) via partial-pivoting Gaussian elimination, `C` reset, and red HUD error banners for insufficient (`< 3`) or collinear points.
- **Extra Credit — Best-Fit Ellipse** (`Extra_Credit/EllipseFitter.h/.cpp`): Direct constrained least-squares ellipse fitting (`E`) enforcing $4ac - b^2 > 0$ via 3×3 block scatter reduction and cubic eigensolution.
- **Companion Web Dashboard** (`Dashboard/`): Responsive dark-navy HTML/CSS/JavaScript project showcase, interactive JS algorithm explorers, and screenshot gallery. *(Companion visualization only — does not remotely control native C++ executables.)*

## Screenshots

| Problem 1: Circle Rasterization | Problem 2: Best-Fit Circle | Extra Credit: Best-Fit Ellipse |
| :---: | :---: | :---: |
| ![Problem 1](Documentation/Screenshots/Problem1_Circle_Rasterization.png) | ![Problem 2](Documentation/Screenshots/Problem2_Best_Fit_Circle.png) | ![Extra Credit](Documentation/Screenshots/ExtraCredit_Best_Fit_Ellipse.png) |

## Quick Links

- [Full Build, Controls & Recruiter Demo Guide](Documentation/README.md)
- [Algorithm & Mathematical Explanation](Documentation/Algorithm_Explanation.md)
- [Build & Live GUI Testing Report](Documentation/Testing_Report.md)
- [Interactive Companion Web Dashboard](Dashboard/index.html)
- [Static & Algorithmic Verification Suite](Tests/verify_algorithms.py)
