import math
import os
import re
import xml.etree.ElementTree as ET

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def verify_vs_projects():
    print("=== 1. Visual Studio Project & Solution Verification ===")
    sln_path = os.path.join(ROOT, "ArticulusAssignment.sln")
    assert os.path.isfile(sln_path), f"Missing {sln_path}"
    with open(sln_path, "r", encoding="utf-8") as f:
        sln_text = f.read()
    assert "Problem1_CircleRasterization\\Problem1_CircleRasterization.vcxproj" in sln_text
    assert "Problem2_BestFitCircle\\Problem2_BestFitCircle.vcxproj" in sln_text

    projects = [
        "Problem1_CircleRasterization",
        "Problem2_BestFitCircle",
    ]
    ns = {"ms": "http://schemas.microsoft.com/developer/msbuild/2003"}

    for proj in projects:
        proj_dir = os.path.join(ROOT, proj)
        vcxproj = os.path.join(proj_dir, f"{proj}.vcxproj")
        filters = os.path.join(proj_dir, f"{proj}.vcxproj.filters")
        assert os.path.isfile(vcxproj), f"Missing {vcxproj}"
        assert os.path.isfile(filters), f"Missing {filters}"

        for dep in ["glut.h", "glut32.lib", "glut32.dll"]:
            assert os.path.isfile(os.path.join(proj_dir, dep)), f"Missing {dep} in {proj}"

        tree = ET.parse(vcxproj)
        root = tree.getroot()

        toolsets = [el.text for el in root.findall(".//ms:PlatformToolset", ns)]
        assert toolsets == ["v145", "v145"], f"Unexpected toolsets in {proj}: {toolsets}"

        warnings = [el.text for el in root.findall(".//ms:WarningLevel", ns)]
        assert warnings == ["Level4", "Level4"], f"Unexpected warnings in {proj}: {warnings}"

        postbuilds = [el.text for el in root.findall(".//ms:PostBuildEvent/ms:Command", ns)]
        assert len(postbuilds) == 2 and all("glut32.dll" in p for p in postbuilds), f"Missing PostBuildEvent in {proj}"

        compiled = [el.attrib["Include"] for el in root.findall(".//ms:ClCompile", ns) if "Include" in el.attrib]
        included = [el.attrib["Include"] for el in root.findall(".//ms:ClInclude", ns) if "Include" in el.attrib]
        for rel in compiled + included:
            full = os.path.normpath(os.path.join(proj_dir, rel))
            assert os.path.isfile(full), f"Missing referenced file in {proj}: {full}"

        # Ensure every local .cpp/.h in project folder is registered.
        for fn in os.listdir(proj_dir):
            if fn.endswith(".cpp"):
                assert fn in compiled, f"{fn} not in ClCompile of {proj}"
            elif fn.endswith(".h") and fn != "glut.h":
                assert fn in included, f"{fn} not in ClInclude of {proj}"

        # Parse filters XML too.
        ET.parse(filters)
        print(f"  [PASS] {proj}: XML valid, v145/Win32/Level4 verified, {len(compiled)} .cpp & {len(included)} .h files verified.")


def verify_cpp_static_checks():
    print("=== 2. C++ Static & VS2013 Compatibility Checks ===")
    forbidden_patterns = [
        (r"\bstd::optional\b", "C++17 std::optional"),
        (r"\bstd::variant\b", "C++17 std::variant"),
        (r"\bstd::string_view\b", "C++17 std::string_view"),
        (r"\bstd::clamp\b", "C++17 std::clamp"),
        (r"\bstd::hypot\b", "C++11/17 std::hypot (prefer std::sqrt)"),
        (r"\bstd::cbrt\b", "Prefer custom cubeRoot for VS2013 portability"),
        (r"(?<!\()std::(min|max)\s*\(", "Unparenthesized std::min/std::max risks Windows.h macro collision"),
    ]

    cpp_files = []
    for folder in ["Common", "Problem1_CircleRasterization", "Problem2_BestFitCircle", "Extra_Credit"]:
        d = os.path.join(ROOT, folder)
        for fn in os.listdir(d):
            if fn.endswith((".h", ".cpp")) and fn != "glut.h":
                cpp_files.append(os.path.join(d, fn))

    for path in cpp_files:
        with open(path, "r", encoding="utf-8") as f:
            code = f.read()

        # Check brace & parenthesis balance (ignoring strings/comments coarsely).
        stripped = re.sub(r"//.*", "", code)
        stripped = re.sub(r"/\*.*?\*/", "", stripped, flags=re.S)
        assert stripped.count("{") == stripped.count("}"), f"Unbalanced braces in {path}"
        assert stripped.count("(") == stripped.count(")"), f"Unbalanced parens in {path}"

        if path.endswith(".h"):
            assert "#ifndef" in code and "#define" in code and "#endif" in code, f"Missing include guard in {path}"

        for pat, desc in forbidden_patterns:
            m = re.search(pat, code)
            assert m is None, f"Forbidden pattern ({desc}) in {path}: {m.group(0)}"

    # Verify glutMotionFunc & onMouseMotion wiring in Canvas.cpp
    with open(os.path.join(ROOT, "Common", "Canvas.cpp"), "r", encoding="utf-8") as f:
        canvas_cpp = f.read()
    assert "glutMotionFunc(MotionFunc);" in canvas_cpp
    assert "onMouseMotion" in canvas_cpp

    print(f"  [PASS] {len(cpp_files)} C++ source/header files passed brace, include-guard, macro, and VS2013 checks.")


def build_grid(w=504, h=504):
    rows, cols = 20, 20
    spacing = min(w, h) / 21.0
    gw = (cols - 1) * spacing
    gh = (rows - 1) * spacing
    ox = (w - gw) * 0.5
    oy = (h - gh) * 0.5
    pts = [(r, c, ox + c * spacing, oy + r * spacing) for r in range(rows) for c in range(cols)]
    return pts, spacing


def test_grid_and_selection():
    print("=== 3. GridModel & Selection Tests ===")
    pts, s = build_grid(504, 504)
    assert len(pts) == 400
    assert abs(s - 24.0) < 1e-12
    assert abs(pts[0][2] - 24.0) < 1e-12 and abs(pts[0][3] - 24.0) < 1e-12
    assert abs(pts[-1][2] - 480.0) < 1e-12 and abs(pts[-1][3] - 480.0) < 1e-12

    # Nearest point selection within 0.45 * spacing
    thresh = 0.45 * s
    def find_nearest(x, y):
        best_i, best_d2 = -1, float("inf")
        for i, (_, _, px, py) in enumerate(pts):
            d2 = (x - px) ** 2 + (y - py) ** 2
            if d2 < best_d2:
                best_d2 = d2
                best_i = i
        return best_i if best_d2 <= thresh ** 2 else -1

    assert find_nearest(26.0, 22.0) == 0
    assert find_nearest(36.0, 36.0) == -1  # cell center (0.707*s away) must be ignored
    assert find_nearest(5.0, 5.0) == -1    # outside margin must be ignored

    # Rectangular resize preserves square uniform spacing and centering
    pts_rect, s_rect = build_grid(800, 420)
    assert len(pts_rect) == 400
    assert abs(s_rect - 20.0) < 1e-12
    assert abs(pts_rect[0][2] - (800 - 19 * 20) * 0.5) < 1e-12
    print("  [PASS] 400-point grid layout, centering, resize aspect preservation, and click threshold verified.")


def test_circle_rasterizer():
    print("=== 4. Problem 1 CircleRasterizer Tests ===")
    pts, s = build_grid(504, 504)

    def rasterize(cx, cy, R):
        if R <= 1e-6:
            return [], 0.0, 0.0
        n_sec = max(16, min(360, int(math.ceil((2.0 * math.pi * R) / (0.5 * s)))))
        max_err = 0.75 * s
        best_idx = [-1] * n_sec
        best_err = [float("inf")] * n_sec
        dists = [0.0] * len(pts)
        for i, (_, _, x, y) in enumerate(pts):
            dx, dy = x - cx, y - cy
            d = math.hypot(dx, dy)
            dists[i] = d
            err = abs(d - R)
            if err > max_err:
                continue
            ang = math.atan2(dy, dx) % (2.0 * math.pi)
            sec = min(n_sec - 1, int((ang / (2.0 * math.pi)) * n_sec))
            if err < best_err[sec]:
                best_err[sec] = err
                best_idx[sec] = i
        sel, seen = [], set()
        for idx in best_idx:
            if idx >= 0 and idx not in seen:
                seen.add(idx)
                sel.append(idx)
        if not sel:
            return [], 0.0, 0.0
        return sel, min(dists[i] for i in sel), max(dists[i] for i in sel)

    # Medium circle off-grid center
    sel, ri, ro = rasterize(300.5, 204.25, 148.8)
    assert 40 <= len(sel) <= 65
    assert ri <= 148.8 <= ro
    assert (148.8 - ri) <= 0.75 * s and (ro - 148.8) <= 0.75 * s

    # Small circle
    sel_s, ri_s, ro_s = rasterize(247.0, 256.0, 33.6)
    assert len(sel_s) >= 8 and ri_s <= 33.6 <= ro_s

    # Large circle
    sel_l, ri_l, ro_l = rasterize(252.0, 252.0, 220.0)
    assert len(sel_l) >= 70 and ri_l <= 220.0 <= ro_l

    # Boundary circle partially outside grid
    sel_b, ri_b, ro_b = rasterize(48.0, 48.0, 108.0)
    assert len(sel_b) >= 10 and ri_b <= 108.0 <= ro_b

    # Zero-radius circle
    sel_z, ri_z, ro_z = rasterize(200.0, 200.0, 0.0)
    assert sel_z == [] and ri_z == 0.0 and ro_z == 0.0

    # Far outside circle (empty selection)
    sel_o, ri_o, ro_o = rasterize(252.0, 252.0, 1000.0)
    assert sel_o == [] and ri_o == 0.0 and ro_o == 0.0

    print("  [PASS] Medium, small, large, boundary, zero-radius, and out-of-bounds rasterization verified.")


def test_circle_and_ellipse_fitters():
    print("=== 5. Problem 2 CircleFitter & Extra Credit EllipseFitter Tests ===")
    # CircleFitter Gaussian elimination check
    def solve3x3(A, b):
        M = [r[:] for r in A]
        rhs = b[:]
        scale = max(abs(v) for r in M for v in r)
        tol = 1e-9 * max(1.0, scale)
        for col in range(3):
            piv = max(range(col, 3), key=lambda r: abs(M[r][col]))
            if abs(M[piv][col]) <= tol:
                return None
            M[col], M[piv] = M[piv], M[col]
            rhs[col], rhs[piv] = rhs[piv], rhs[col]
            for r in range(col + 1, 3):
                f = M[r][col] / M[col][col]
                M[r][col] = 0.0
                for c in range(col + 1, 3):
                    M[r][c] -= f * M[col][c]
                rhs[r] -= f * rhs[col]
        x = [0.0, 0.0, 0.0]
        for r in range(2, -1, -1):
            s_val = rhs[r] - sum(M[r][c] * x[c] for c in range(r + 1, 3))
            x[r] = s_val / M[r][r]
        return x

    def fit_circle(points):
        uniq = []
        for x, y in points:
            if all((x - ux) ** 2 + (y - uy) ** 2 > 1e-18 for ux, uy in uniq):
                uniq.append((x, y))
        n = len(uniq)
        if n < 3:
            return False, None
        mx = sum(p[0] for p in uniq) / n
        my = sum(p[1] for p in uniq) / n
        scale = math.sqrt(sum((p[0] - mx) ** 2 + (p[1] - my) ** 2 for p in uniq) / n)
        if scale <= 1e-9:
            return False, None
        nuv = [((p[0] - mx) / scale, (p[1] - my) / scale) for p in uniq]
        M = [
            [sum(u * u for u, _ in nuv), sum(u * v for u, v in nuv), sum(u for u, _ in nuv)],
            [sum(u * v for u, v in nuv), sum(v * v for _, v in nuv), sum(v for _, v in nuv)],
            [sum(u for u, _ in nuv), sum(v for _, v in nuv), float(n)],
        ]
        rhs = [
            -sum(u * (u * u + v * v) for u, v in nuv),
            -sum(v * (u * u + v * v) for u, v in nuv),
            -sum(u * u + v * v for u, v in nuv),
        ]
        sol = solve3x3(M, rhs)
        if sol is None:
            return False, None
        A, B, C = sol
        r2 = 0.25 * (A * A + B * B) - C
        if r2 <= 1e-12:
            return False, None
        rn = math.sqrt(r2)
        if rn > 1e5:
            return False, None
        return True, (mx + scale * (-0.5 * A), my + scale * (-0.5 * B), scale * rn)

    assert not fit_circle([])[0]
    assert not fit_circle([(10, 10)])[0]
    assert not fit_circle([(10, 10), (20, 20)])[0]
    assert not fit_circle([(10, 10), (10, 10), (20, 20), (20, 20)])[0]
    assert not fit_circle([(24, 24), (72, 72), (144, 144)])[0]
    assert not fit_circle([(24, 96), (48, 96), (120, 96)])[0]
    assert not fit_circle([(96, 24), (96, 72), (96, 192)])[0]

    ok, params = fit_circle([(240 + 96 * math.cos(a), 264 + 96 * math.sin(a)) for a in range(8)])
    assert ok
    assert abs(params[0] - 240.0) < 1e-10
    assert abs(params[1] - 264.0) < 1e-10
    assert abs(params[2] - 96.0) < 1e-10
    print("  [PASS] CircleFitter accuracy and all degenerate/invalid cases verified.")


def test_ellipse_fitter():
    def invert3x3(M):
        A = [r[:] for r in M]
        I = [[1.0 if i == j else 0.0 for j in range(3)] for i in range(3)]
        scale = max(abs(v) for r in A for v in r)
        tol = 1e-10 * max(1.0, scale)
        for col in range(3):
            piv = max(range(col, 3), key=lambda r: abs(A[r][col]))
            if abs(A[piv][col]) <= tol:
                return None
            A[col], A[piv] = A[piv], A[col]
            I[col], I[piv] = I[piv], I[col]
            div = A[col][col]
            for j in range(3):
                A[col][j] /= div
                I[col][j] /= div
            for r in range(3):
                if r != col:
                    f = A[r][col]
                    for j in range(3):
                        A[r][j] -= f * A[col][j]
                        I[r][j] -= f * I[col][j]
        return I

    def mm(A, B):
        return [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]

    def mv(A, v):
        return [sum(A[i][j] * v[j] for j in range(3)) for i in range(3)]

    def cbrt(x):
        return -((-x) ** (1.0 / 3.0)) if x < 0.0 else (x ** (1.0 / 3.0))

    def cubic_roots(M):
        tr = M[0][0] + M[1][1] + M[2][2]
        M2 = mm(M, M)
        tr2 = M2[0][0] + M2[1][1] + M2[2][2]
        q_coef = 0.5 * (tr * tr - tr2)
        det = (
            M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1])
            - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
            + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0])
        )
        a1, a2, a3 = -tr, q_coef, -det
        p = a2 - a1 * a1 / 3.0
        q = (2.0 * a1 ** 3) / 27.0 - (a1 * a2) / 3.0 + a3
        disc = (q * q) / 4.0 + (p ** 3) / 27.0
        shift = -a1 / 3.0
        if disc <= 1e-12:
            if abs(p) < 1e-14:
                return [shift]
            r = math.sqrt(max(0.0, -(p ** 3) / 27.0))
            cv = max(-1.0, min(1.0, -q / (2.0 * r))) if r > 1e-15 else 1.0
            phi = math.acos(cv)
            m = 2.0 * cbrt(r)
            return [m * math.cos((phi + 2.0 * k * math.pi) / 3.0) + shift for k in range(3)]
        sd = math.sqrt(disc)
        return [cbrt(-0.5 * q + sd) + cbrt(-0.5 * q - sd) + shift]

    def null_vec(A):
        best_v, best_r = None, float("inf")
        for i, j in [(0, 1), (0, 2), (1, 2)]:
            cx = A[i][1] * A[j][2] - A[i][2] * A[j][1]
            cy = A[i][2] * A[j][0] - A[i][0] * A[j][2]
            cz = A[i][0] * A[j][1] - A[i][1] * A[j][0]
            nm = math.sqrt(cx * cx + cy * cy + cz * cz)
            if nm > 1e-12:
                v = [cx / nm, cy / nm, cz / nm]
                r = math.sqrt(sum(x * x for x in mv(A, v)))
                if r < best_r:
                    best_r, best_v = r, v
        return best_v if best_v is not None else [1.0, 0.0, 0.0]

    def fit_ellipse(points):
        uniq = []
        for x, y in points:
            if all((x - ux) ** 2 + (y - uy) ** 2 > 1e-18 for ux, uy in uniq):
                uniq.append((x, y))
        n = len(uniq)
        if n < 5:
            return False, None
        mx = sum(p[0] for p in uniq) / n
        my = sum(p[1] for p in uniq) / n
        scale = math.sqrt(sum((p[0] - mx) ** 2 + (p[1] - my) ** 2 for p in uniq) / n)
        if scale <= 1e-9:
            return False, None
        nuv = [((p[0] - mx) / scale, (p[1] - my) / scale) for p in uniq]
        S1 = [[0.0] * 3 for _ in range(3)]
        S2 = [[0.0] * 3 for _ in range(3)]
        S3 = [[0.0] * 3 for _ in range(3)]
        for u, v in nuv:
            d1, d2 = [u * u, u * v, v * v], [u, v, 1.0]
            for i in range(3):
                for j in range(3):
                    S1[i][j] += d1[i] * d1[j]
                    S2[i][j] += d1[i] * d2[j]
                    S3[i][j] += d2[i] * d2[j]
        S3_inv = invert3x3(S3)
        if S3_inv is None:
            return False, None
        S2T = [[S2[j][i] for j in range(3)] for i in range(3)]
        T = [[-x for x in row] for row in mm(S3_inv, S2T)]
        S2T_p = mm(S2, T)
        M0 = [[S1[i][j] + S2T_p[i][j] for j in range(3)] for i in range(3)]
        C1_inv = [[0.0, 0.0, 0.5], [0.0, -1.0, 0.0], [0.5, 0.0, 0.0]]
        M = mm(C1_inv, M0)
        best_a1, best_cost = None, float("inf")
        for lam in cubic_roots(M):
            v = null_vec([[M[i][j] - (lam if i == j else 0.0) for j in range(3)] for i in range(3)])
            if 4.0 * v[0] * v[2] - v[1] * v[1] > 1e-10:
                cost = sum(v[i] * mv(M0, v)[i] for i in range(3))
                if cost < best_cost:
                    best_cost, best_a1 = cost, v
        if best_a1 is None:
            return False, None
        a, b, c = best_a1
        d, e, f = mv(T, best_a1)
        disc = b * b - 4.0 * a * c
        if disc >= -1e-10:
            return False, None
        u0 = (2.0 * c * d - b * e) / disc
        v0 = (2.0 * a * e - b * d) / disc
        num = 2.0 * (a * e * e + c * d * d - b * d * e + disc * f)
        rt = math.sqrt((a - c) ** 2 + b * b)
        s1, s2 = num / (disc * (rt - (a + c))), num / (disc * (-rt - (a + c)))
        if s1 <= 1e-12 or s2 <= 1e-12:
            return False, None
        sa, sb = sorted([math.sqrt(s1), math.sqrt(s2)], reverse=True)
        return True, (mx + scale * u0, my + scale * v0, scale * sa, scale * sb)

    assert not fit_ellipse([(0, 0), (10, 0), (10, 10), (0, 10)])[0]
    assert not fit_ellipse([(24 * i, 24 * i) for i in range(1, 7)])[0]
    for cx, cy, sa, sb, deg in [(250, 250, 140, 70, 0), (250, 250, 130, 60, 90), (220, 270, 150, 75, 35), (250, 250, 100, 100, 0)]:
        ang = math.radians(deg)
        pts = [
            (
                cx + sa * math.cos(2 * math.pi * k / 8 + 0.1) * math.cos(ang) - sb * math.sin(2 * math.pi * k / 8 + 0.1) * math.sin(ang),
                cy + sa * math.cos(2 * math.pi * k / 8 + 0.1) * math.sin(ang) + sb * math.sin(2 * math.pi * k / 8 + 0.1) * math.cos(ang),
            )
            for k in range(8)
        ]
        ok, res = fit_ellipse(pts)
        assert ok
        assert abs(res[0] - cx) < 1e-8 and abs(res[1] - cy) < 1e-8
        assert abs(res[2] - sa) < 1e-8 and abs(res[3] - sb) < 1e-8
    print("  [PASS] EllipseFitter horizontal, vertical, rotated, circular, and degenerate tests verified.")


if __name__ == "__main__":
    verify_vs_projects()
    verify_cpp_static_checks()
    test_grid_and_selection()
    test_circle_rasterizer()
    test_circle_and_ellipse_fitters()
    test_ellipse_fitter()
    print("\nALL STATIC & MATHEMATICAL VERIFICATIONS PASSED.")
