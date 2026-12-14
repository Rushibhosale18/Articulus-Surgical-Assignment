# Testing Report

## 1. Environments Verified

1. **C++ / MSVC Build Toolchain**: Visual Studio Build Tools 2026 (`18.8.0+12009.203`), MSVC `14.51.36231` (`HostX64\x86`), Platform Toolset `v145`, Windows 11 SDK `10.0.26100.0`, `/W4` warning level, `Win32` architecture.
2. **Native Win32 OpenGL/GLUT GUI Execution**: Automated `PostMessage` mouse events, hardware `keybd_event` keystrokes, `DwmGetWindowAttribute` + `CopyFromScreen` captures, and `stdout`/`stderr` verification on `Release\Problem1_CircleRasterization.exe` and `Release\Problem2_BestFitCircle.exe` (`600×680` logical window, `750×850` client at 125% DPI).
3. **Companion Web Dashboard Browser QA**: Verified at `http://127.0.0.1:8765/Dashboard/index.html` across `1280×800` (desktop) and `390×844` (mobile) viewports.
4. **Static & Mathematical Unit Suite**: `Tests\verify_algorithms.py`.

---

## 2. C++ Compilation Results

| Target | Configuration | Platform | Warnings | Errors | Post-Build `glut32.dll` | Status |
|---|---|---|---|---|---|---|
| `Problem1_CircleRasterization` | `Debug` | `Win32` | 0 | 0 | Copied to `Debug\glut32.dll` | **Pass** |
| `Problem2_BestFitCircle` | `Debug` | `Win32` | 0 | 0 | Copied to `Debug\glut32.dll` | **Pass** |
| `Problem1_CircleRasterization` | `Release` | `Win32` | 0 | 0 | Copied to `Release\glut32.dll` | **Pass** |
| `Problem2_BestFitCircle` | `Release` | `Win32` | 0 | 0 | Copied to `Release\glut32.dll` | **Pass** |

---

## 3. Native OpenGL Live GUI Test Results

| Test | Expected result | Actual result | Status |
|---|---|---|---|
| Problem 1 initial dark-navy HUD & grid | 400 gray points on subtle lattice inside framed grid card with top/bottom HUD | Verified in `Screenshots/Problem1_Initial_Grid.png` | **Pass** |
| Problem 1 mouse drag preview | Smooth preview circle + center crosshair + live radius readout | Verified in `Screenshots/Problem1_Dragging_Preview.png` | **Pass** |
| Problem 1 rasterization & bounds | Blue points, thick blue original circle, thin red inner/outer circles, metrics in HUD | Verified in `Screenshots/Problem1_Circle_Rasterization.png` (`Center=(345, 290), Radius=162.816, SelectedPoints=49, InnerRadius=144.997, OuterRadius=180.258`) | **Pass** |
| Problem 1 second circle reset & `C` clear | New drag clears prior circle; `C` resets to 400 gray points; `ESC` exits cleanly | Verified in `Problem1_Second_Circle_Reset.png` (`Center=(191, 225), Radius=64, SelectedPoints=20`), `Problem1_After_Key_C_Reset.png`, and `Clean ESC exit: True` | **Pass** |
| Problem 2 empty clicks & invalid inputs | Margin/midpoint clicks ignored; `0`, `1`, `2`, `3` collinear points show red HUD & `stderr` errors | Verified in `Screenshots/Problem2_Error_Handling.png` and `stderr` rejections | **Pass** |
| Problem 2 best-fit circle (`G`) & `C` clear | Fitted blue circle + center/radius/RMS residual displayed; `C` clears all; `ESC` exits | Verified in `Screenshots/Problem2_Best_Fit_Circle.png` (`Center=(300, 334), Radius=137.277, RMS Residual=4.82044`), `Problem2_After_Clear.png`, and `Clean ESC exit: True` | **Pass** |
| Extra Credit best-fit ellipse (`E`) | Rejects `< 5` pts safely; renders rotated green ellipse + center, semi-axes, and angle | Verified in `Screenshots/ExtraCredit_Best_Fit_Ellipse.png` (`Center=(314.193, 336.93), SemiAxes=(189.458, 100.219), Angle=138.071 deg`) | **Pass** |

---

## 4. Companion Web Dashboard Browser QA

| Check | Viewport | Result | Status |
|---|---|---|---|
| Asset loading & console errors | `1280×800` | HTTP 200 on all HTML/CSS/JS/PNG files; 0 console errors; 0 failed requests | **Pass** |
| All 6 sidebar views & JS simulators | `1280×800` | Verified view switching, Problem 1 sample rasterization (`50` pts), Problem 2 circle fit + collinear error banner, Extra Credit ellipse fit, and Lightbox gallery | **Pass** |
| Responsive layout & horizontal overflow fix | `1280×800` & `390×844` | Fixed CSS Grid `min-width: 0` overflow on `Algorithm Details` and replaced raw `$...$`/backticks with HTML `<code>` & Unicode math; confirmed `0` horizontal page overflow and clean mobile drawer navigation | **Pass** |

---

## 5. Captured Screenshots

All 10 genuine OpenGL application screenshots are saved in `Documentation\Screenshots\`:
- `Problem1_Initial_Grid.png`
- `Problem1_Dragging_Preview.png`
- `Problem1_Circle_Rasterization.png`
- `Problem1_Second_Circle_Reset.png`
- `Problem1_After_Key_C_Reset.png`
- `Problem2_Initial_Grid.png`
- `Problem2_Error_Handling.png`
- `Problem2_Best_Fit_Circle.png`
- `Problem2_After_Clear.png`
- `ExtraCredit_Best_Fit_Ellipse.png`
