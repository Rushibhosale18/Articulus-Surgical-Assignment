# Algorithm & Architecture Explanation

This document explains the architectural design, coordinate conventions, and mathematical algorithms implemented for the Articulus C++ assignment.

---

## 1. Architecture & Coordinate System

### Separation of Responsibilities
- **`Canvas`** (`Common/Canvas.h/.cpp`): Preserves the supplied GLUT/OpenGL singleton window framework, extends it with `onMouseMotion` (registered via `glutMotionFunc`) and `onReshape`, and adds `drawCircleFloat` and `drawEllipseFloat` without breaking the original integer `drawCircle` helper.
- **`GridModel`** (`Common/GridModel.h/.cpp`): Stores the `20 × 20 = 400` grid points (`GRID_ROWS = 20`, `GRID_COLUMNS = 20`) with `(row, col, x, y, selected)`. Logical grid indices are decoupled from pixel coordinates.
- **`GeometryUtils`** (`Common/GeometryUtils.h/.cpp`): Pure C++ math utilities independent of OpenGL.
- **`CircleRasterizer`** (`Problem1_CircleRasterization/`): Pure C++ rasterization and inner/outer radius computation.
- **`CircleFitter`** (`Problem2_BestFitCircle/`): Pure C++ algebraic least-squares solver with Gaussian elimination and partial pivoting.
- **`EllipseFitter`** (`Extra_Credit/`): Pure C++ direct constrained least-squares ellipse solver.

### Coordinate Mapping & Window Resizing
- Mouse events and `GridModel` coordinates use **upper-left origin** (`+X` right, `+Y` down).
- `Canvas::drawPoint`, `drawCircle`, `drawCircleFloat`, and `drawEllipseFloat` perform the single Y-inversion `glY = _height - cy` (plus `+0.5f` pixel-center offset) when submitting OpenGL vertices, avoiding double-conversion bugs.
- `GridModel::updateLayout(width, height, topMargin, bottomMargin)` computes a uniform cell spacing inside the usable height (`availHeight = height - topMargin - bottomMargin`):
  $$\text{spacing} = \frac{\min(\text{width}, \text{availHeight})}{\max(\text{GRID\_ROWS}, \text{GRID\_COLUMNS}) + 1}$$
  and centers the `19 × spacing` grid inside `(width, height)` between the top and bottom HUD bars. Even on non-square window resizes, the grid retains a 1:1 aspect ratio so circles remain geometrically circular, and existing selections are preserved.

### Nearest-Point Selection (Problem 2)
On left-click at `(x, y)`, `GridModel::findNearestPoint` finds the grid point minimizing squared Euclidean distance and accepts it only if:
$$d \le 0.45 \times \text{spacing}$$
Because `0.45 < 0.5`, neighboring hit circles never overlap, and clicks in margins or midpoints between dots are ignored.

---

## 2. Problem 1: Circle Rasterization

### Mouse Dragging & Radius Calculation
- **Left mouse down**: Captures exact floating-point `(x, y)` as `(centerX, centerY)` without snapping to the grid, resets all prior results and selections, and enables `_isDragging`.
- **Mouse motion** (`onMouseMotion` via `glutMotionFunc`): Updates `radius = sqrt((x - centerX)^2 + (y - centerY)^2)` in double precision and refreshes the temporary preview circle.
- **Left mouse up**: Finalizes `radius` and runs `CircleRasterizer::rasterize`.

### Angular-Sector Rasterization Strategy
A naive fixed threshold like `|d - R| <= threshold` alone can select thick bands or miss points on diagonal arcs if the threshold is tuned too tight or too loose. Instead, `CircleRasterizer` uses **adaptive angular-sector nearest-point selection**:

1. **Zero-radius / degenerate guard**: If `radius <= 1e-6`, `spacing <= 0`, or coordinates are non-finite, the function resets selections and returns safely with `hasSelectedPoints = false`.
2. **Adaptive sector count**: Divide `[0, 2π)` into
   $$N_{\text{sectors}} = \operatorname{clamp}\left(\left\lceil \frac{2\pi R}{0.5 \cdot \text{spacing}} \right\rceil, 16, 360\right)$$
   Each sector spans roughly half a grid spacing along the circumference, scaling naturally for both small and large circles.
3. **Radial error filtering**: For each of the 400 grid points, compute:
   $$d_i = \sqrt{(x_i - c_x)^2 + (y_i - c_y)^2}, \qquad \text{error}_i = |d_i - R|$$
   Points with `error_i > 0.75 * spacing` are discarded (a square cell's half-diagonal is $\frac{\sqrt{2}}{2} \approx 0.7071 \cdot \text{spacing}$, so `0.75 * spacing` covers every cell intersected by the circle while excluding interior points).
4. **Per-sector minimum & deduplication**: Each candidate is assigned to sector $\lfloor \frac{\theta_i}{2\pi} N_{\text{sectors}} \rfloor$, where $\theta_i = \operatorname{atan2}(y_i - c_y, x_i - c_x) \bmod 2\pi$. Each sector keeps only the point with the smallest `error_i`. Empty sectors (e.g., arcs extending outside the 20×20 grid) are safely skipped, and selected indices are deduplicated across adjacent sectors.

**Why this approach is appropriate**: It guarantees $O(N_{\text{grid}})$ runtime (400 iterations, constant time), produces a thin, symmetric, gap-free boundary around the circle at any scale, never selects interior points, and degrades gracefully when a circle partially leaves the grid.

### Inner & Outer Boundary Circles
Using the original (un-snapped) center `(centerX, centerY)` and the set $S$ of selected grid points:
$$r_{\text{inner}} = \min_{p \in S} d(p, \text{center}), \qquad r_{\text{outer}} = \max_{p \in S} d(p, \text{center})$$
This matches the assignment interpretation where the thin red inner and outer circles bound all highlighted blue grid points from the user's original center. If $S$ is empty, inner/outer circles are omitted safely without crashing.

---

## 3. Problem 2: Algebraic Least-Squares Best-Fit Circle

### Mathematical Formulation
A circle with center $(a, b)$ and radius $r$ satisfies:
$$(x - a)^2 + (y - b)^2 = r^2 \iff x^2 + y^2 + Ax + By + C = 0$$
where $A = -2a$, $B = -2b$, and $C = a^2 + b^2 - r^2$.

### Coordinate Centering & RMS Scaling
To prevent large-coordinate cancellation in $\sum x^4$ terms, `CircleFitter::fit` deduplicates points (within `1e-9` px), computes the centroid $(\bar{x}, \bar{y})$ and RMS spread $s = \sqrt{\frac{1}{n}\sum ((x_i - \bar{x})^2 + (y_i - \bar{y})^2)}$, and normalizes:
$$u_i = \frac{x_i - \bar{x}}{s}, \qquad v_i = \frac{y_i - \bar{y}}{s}$$
Minimizing $\sum_{i=1}^n (u_i^2 + v_i^2 + A' u_i + B' v_i + C')^2$ yields the symmetric $3 \times 3$ normal equations:
$$\begin{bmatrix} \sum u_i^2 & \sum u_i v_i & \sum u_i \\ \sum u_i v_i & \sum v_i^2 & \sum v_i \\ \sum u_i & \sum v_i & n \end{bmatrix} \begin{bmatrix} A' \\ B' \\ C' \end{bmatrix} = \begin{bmatrix} -\sum u_i(u_i^2 + v_i^2) \\ -\sum v_i(u_i^2 + v_i^2) \\ -\sum (u_i^2 + v_i^2) \end{bmatrix}$$

### Gaussian Elimination with Partial Pivoting
`CircleFitter::solveLinearSystem3x3` solves the $3 \times 3$ system without external libraries:
1. Computes the matrix scale $\max |M_{ij}|$ and pivot tolerance $\tau = 10^{-9} \max(1, \text{scale})$.
2. At each column, swaps the row with the largest absolute pivot to the diagonal.
3. If the best pivot is $\le \tau$ (indicating collinear or rank-deficient points), aborts cleanly.
4. Performs forward elimination and back substitution, checking finiteness at every step.

### Parameter Recovery & Validation
From $(A', B', C')$:
$$a' = -\frac{A'}{2}, \quad b' = -\frac{B'}{2}, \quad r'^2 = \frac{A'^2 + B'^2}{4} - C'$$
After verifying $r'^2 > 10^{-12}$ and $r' \le 10^5$ (rejecting nearly collinear arcs whose radius diverges), parameters are mapped back to canvas space:
$$a = \bar{x} + s a', \quad b = \bar{y} + s b', \quad r = s \sqrt{r'^2}$$
Inputs with `< 3` distinct points, repeated points, collinear points, nearly collinear points, or non-finite values are rejected with a clear console error message and no fabricated circle is rendered.

---

## 4. Extra Credit: Direct Constrained Best-Fit Ellipse

`EllipseFitter` (`Extra_Credit/EllipseFitter.h/.cpp`) fits the general conic $a x^2 + b x y + c y^2 + d x + e y + f = 0$ subject to the ellipse constraint $4ac - b^2 > 0$ using a block-reduced $3 \times 3$ direct least-squares formulation:
1. Deduplicates points (requiring $\ge 5$ distinct points) and applies the same centroid + RMS scaling.
2. Separates quadratic terms $D_1 = [u^2, uv, v^2]$ and linear terms $D_2 = [u, v, 1]$ into scatter blocks $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$.
3. Inverts $S_3$ via $3 \times 3$ Gauss-Jordan elimination (rejecting collinear sets where $S_3$ is singular) and forms the reduced $3 \times 3$ matrix $M = C_1^{-1}(S_1 - S_2 S_3^{-1} S_2^T)$.
4. Solves the cubic characteristic polynomial of $M$ analytically, extracts the null vector $[a, b, c]^T$ satisfying $4ac - b^2 > 0$, recovers $[d, e, f]^T = -S_3^{-1} S_2^T [a, b, c]^T$, and extracts center, semi-major/semi-minor axes, and rotation angle $\theta$ (disambiguating major-axis angle by evaluating algebraic residual).
5. `Canvas::drawEllipseFloat` renders the rotated ellipse using a 180-segment `GL_LINE_LOOP` with proper Y-axis inversion.
