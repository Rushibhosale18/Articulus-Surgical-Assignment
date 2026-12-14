(() => {
  "use strict";

  const VIEW_META = {
    dashboard: {
      title: "Project Dashboard",
      subtitle: "Articulus Software Engineer (C++) Technical Assignment — Showcase & Documentation"
    },
    rasterization: {
      title: "Problem 1: Circle Rasterization",
      subtitle: "Interactive JS simulation mirroring the C++ angular-sector rasterization algorithm"
    },
    "best-fit-circle": {
      title: "Problem 2: Best-Fit Circle",
      subtitle: "Interactive JS simulation mirroring centered algebraic least-squares & Gaussian elimination"
    },
    "best-fit-ellipse": {
      title: "Extra Credit: Best-Fit Ellipse",
      subtitle: "Interactive JS simulation mirroring constrained 3x3 direct ellipse fitting"
    },
    algorithms: {
      title: "Algorithm Details",
      subtitle: "Coordinate mapping, sector selection, normal equations, and numerical stability"
    },
    testing: {
      title: "Testing Results & Screenshots",
      subtitle: "Verified MSVC Win32 builds, automated GUI logs, and genuine OpenGL captures"
    }
  };

  // --- Navigation ---
  const sidebar = document.getElementById("sidebar");
  const backdrop = document.getElementById("sidebarBackdrop");
  const menuToggle = document.getElementById("menuToggle");
  const viewTitle = document.getElementById("viewTitle");
  const viewSubtitle = document.getElementById("viewSubtitle");
  const navItems = document.querySelectorAll(".nav-item");
  const views = document.querySelectorAll(".view");

  function setDrawerOpen(open) {
    sidebar.classList.toggle("open", open);
    backdrop.classList.toggle("open", open);
  }

  function switchView(viewId) {
    navItems.forEach((btn) => btn.classList.toggle("active", btn.dataset.view === viewId));
    views.forEach((sec) => sec.classList.toggle("active", sec.id === `view-${viewId}`));
    if (VIEW_META[viewId]) {
      viewTitle.textContent = VIEW_META[viewId].title;
      viewSubtitle.textContent = VIEW_META[viewId].subtitle;
    }
    setDrawerOpen(false);
  }

  navItems.forEach((btn) => btn.addEventListener("click", () => switchView(btn.dataset.view)));
  document.querySelectorAll("[data-jump]").forEach((btn) => {
    btn.addEventListener("click", () => switchView(btn.dataset.jump));
  });
  menuToggle.addEventListener("click", () => setDrawerOpen(!sidebar.classList.contains("open")));
  backdrop.addEventListener("click", () => setDrawerOpen(false));

  // --- Lightbox Gallery ---
  const lightbox = document.getElementById("lightbox");
  const lightboxImg = document.getElementById("lightboxImg");
  const lightboxCaption = document.getElementById("lightboxCaption");
  const lightboxClose = document.getElementById("lightboxClose");

  document.querySelectorAll(".shot-card").forEach((card) => {
    card.addEventListener("click", () => {
      lightboxImg.src = card.dataset.src;
      lightboxImg.alt = card.dataset.caption;
      lightboxCaption.textContent = card.dataset.caption;
      lightbox.classList.remove("hidden");
    });
  });

  function closeLightbox() {
    lightbox.classList.add("hidden");
  }
  lightboxClose.addEventListener("click", closeLightbox);
  lightbox.addEventListener("click", (e) => {
    if (e.target === lightbox) closeLightbox();
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !lightbox.classList.contains("hidden")) closeLightbox();
  });

  // --- Shared 20x20 Grid Helpers ---
  const ROWS = 20;
  const COLS = 20;

  function buildGridPoints(size) {
    const spacing = size / (COLS + 1);
    const ox = spacing;
    const oy = spacing;
    const pts = [];
    for (let r = 0; r < ROWS; r++) {
      for (let c = 0; c < COLS; c++) {
        pts.push({ row: r, col: c, x: ox + c * spacing, y: oy + r * spacing, selected: false });
      }
    }
    return { pts, spacing };
  }

  function drawGridBase(ctx, size, pts, spacing) {
    ctx.clearRect(0, 0, size, size);
    ctx.fillStyle = "#0b1120";
    ctx.fillRect(0, 0, size, size);

    // Subtle coordinate lattice lines
    ctx.strokeStyle = "rgba(59, 130, 246, 0.12)";
    ctx.lineWidth = 1;
    const minX = pts[0].x;
    const maxX = pts[pts.length - 1].x;
    const minY = pts[0].y;
    const maxY = pts[pts.length - 1].y;
    for (let i = 0; i < ROWS; i++) {
      const y = pts[i * COLS].y;
      ctx.beginPath();
      ctx.moveTo(minX, y);
      ctx.lineTo(maxX, y);
      ctx.stroke();

      const x = pts[i].x;
      ctx.beginPath();
      ctx.moveTo(x, minY);
      ctx.lineTo(x, maxY);
      ctx.stroke();
    }

    // 400 grid points
    for (const p of pts) {
      if (p.selected) {
        ctx.fillStyle = "rgba(59, 130, 246, 0.32)";
        ctx.beginPath();
        ctx.arc(p.x, p.y, 7.5, 0, Math.PI * 2);
        ctx.fill();

        ctx.fillStyle = "#3b82f6";
        ctx.beginPath();
        ctx.arc(p.x, p.y, 4.5, 0, Math.PI * 2);
        ctx.fill();
      } else {
        ctx.fillStyle = "#7c8ba6";
        ctx.beginPath();
        ctx.arc(p.x, p.y, 4.2, 0, Math.PI * 2);
        ctx.fill();
      }
    }
    return spacing;
  }

  function getCanvasCoords(canvas, evt) {
    const rect = canvas.getBoundingClientRect();
    return {
      x: ((evt.clientX - rect.left) / rect.width) * canvas.width,
      y: ((evt.clientY - rect.top) / rect.height) * canvas.height
    };
  }

  // --- Simulator 1: Problem 1 Circle Rasterization ---
  const p1Canvas = document.getElementById("p1Canvas");
  const p1Ctx = p1Canvas.getContext("2d");
  const p1State = {
    ...buildGridPoints(p1Canvas.width),
    dragging: false,
    finalized: false,
    cx: 0,
    cy: 0,
    r: 0,
    innerR: 0,
    outerR: 0,
    count: 0
  };

  function rasterizeP1(cx, cy, r) {
    p1State.pts.forEach((p) => { p.selected = false; });
    p1State.cx = cx;
    p1State.cy = cy;
    p1State.r = r;
    p1State.innerR = 0;
    p1State.outerR = 0;
    p1State.count = 0;
    if (r <= 1e-4) return;

    const s = p1State.spacing;
    const numSectors = Math.max(16, Math.min(360, Math.ceil((2 * Math.PI * r) / (0.5 * s))));
    const maxErr = 0.75 * s;
    const bestIdx = new Array(numSectors).fill(-1);
    const bestErr = new Array(numSectors).fill(Infinity);
    const dists = new Array(p1State.pts.length);

    p1State.pts.forEach((p, i) => {
      const dx = p.x - cx;
      const dy = p.y - cy;
      const d = Math.hypot(dx, dy);
      dists[i] = d;
      const err = Math.abs(d - r);
      if (err > maxErr) return;
      let ang = Math.atan2(dy, dx) % (2 * Math.PI);
      if (ang < 0) ang += 2 * Math.PI;
      const sec = Math.min(numSectors - 1, Math.floor((ang / (2 * Math.PI)) * numSectors));
      if (err < bestErr[sec]) {
        bestErr[sec] = err;
        bestIdx[sec] = i;
      }
    });

    const chosen = new Set();
    bestIdx.forEach((idx) => {
      if (idx >= 0 && !chosen.has(idx)) {
        chosen.add(idx);
        p1State.pts[idx].selected = true;
      }
    });

    p1State.count = chosen.size;
    if (chosen.size > 0) {
      let minD = Infinity;
      let maxD = 0;
      chosen.forEach((idx) => {
        if (dists[idx] < minD) minD = dists[idx];
        if (dists[idx] > maxD) maxD = dists[idx];
      });
      p1State.innerR = minD;
      p1State.outerR = maxD;
    }
  }

  function renderP1() {
    drawGridBase(p1Ctx, p1Canvas.width, p1State.pts, p1State.spacing);
    if (p1State.dragging && p1State.r > 0) {
      p1Ctx.strokeStyle = "#60a5fa";
      p1Ctx.lineWidth = 2;
      p1Ctx.beginPath();
      p1Ctx.arc(p1State.cx, p1State.cy, p1State.r, 0, Math.PI * 2);
      p1Ctx.stroke();
    } else if (p1State.finalized) {
      if (p1State.r > 0) {
        p1Ctx.strokeStyle = "#3b82f6";
        p1Ctx.lineWidth = 3.2;
        p1Ctx.beginPath();
        p1Ctx.arc(p1State.cx, p1State.cy, p1State.r, 0, Math.PI * 2);
        p1Ctx.stroke();
      }
      if (p1State.count > 0) {
        p1Ctx.strokeStyle = "#ef4444";
        p1Ctx.lineWidth = 1.4;
        [p1State.innerR, p1State.outerR].forEach((rad) => {
          if (rad > 0) {
            p1Ctx.beginPath();
            p1Ctx.arc(p1State.cx, p1State.cy, rad, 0, Math.PI * 2);
            p1Ctx.stroke();
          }
        });
      }
    }

    document.getElementById("p1Center").textContent =
      p1State.dragging || p1State.finalized ? `(${p1State.cx.toFixed(1)}, ${p1State.cy.toFixed(1)})` : "—";
    document.getElementById("p1Radius").textContent =
      p1State.dragging || p1State.finalized ? `${p1State.r.toFixed(1)} px` : "—";
    document.getElementById("p1Count").textContent = `${p1State.count}`;
    document.getElementById("p1Inner").textContent = p1State.count > 0 ? `${p1State.innerR.toFixed(1)} px` : "—";
    document.getElementById("p1Outer").textContent = p1State.count > 0 ? `${p1State.outerR.toFixed(1)} px` : "—";
  }

  p1Canvas.addEventListener("pointerdown", (e) => {
    const pos = getCanvasCoords(p1Canvas, e);
    p1State.pts.forEach((p) => { p.selected = false; });
    p1State.cx = pos.x;
    p1State.cy = pos.y;
    p1State.r = 0;
    p1State.count = 0;
    p1State.dragging = true;
    p1State.finalized = false;
    p1Canvas.setPointerCapture(e.pointerId);
    renderP1();
  });

  p1Canvas.addEventListener("pointermove", (e) => {
    if (!p1State.dragging) return;
    const pos = getCanvasCoords(p1Canvas, e);
    p1State.r = Math.hypot(pos.x - p1State.cx, pos.y - p1State.cy);
    renderP1();
  });

  p1Canvas.addEventListener("pointerup", (e) => {
    if (!p1State.dragging) return;
    const pos = getCanvasCoords(p1Canvas, e);
    p1State.dragging = false;
    p1State.finalized = true;
    rasterizeP1(p1State.cx, p1State.cy, Math.hypot(pos.x - p1State.cx, pos.y - p1State.cy));
    renderP1();
  });

  document.getElementById("p1ResetBtn").addEventListener("click", () => {
    p1State.pts.forEach((p) => { p.selected = false; });
    p1State.dragging = false;
    p1State.finalized = false;
    p1State.count = 0;
    renderP1();
  });

  document.getElementById("p1SampleBtn").addEventListener("click", () => {
    p1State.dragging = false;
    p1State.finalized = true;
    rasterizeP1(295, 232, 148);
    renderP1();
  });

  // --- Shared Linear Solver (Gaussian Elimination with Partial Pivoting) ---
  function solve3x3(A, b) {
    const M = A.map((r) => r.slice());
    const rhs = b.slice();
    let maxScale = 0;
    for (let r = 0; r < 3; r++) {
      for (let c = 0; c < 3; c++) maxScale = Math.max(maxScale, Math.abs(M[r][c]));
    }
    const tol = 1e-9 * Math.max(1, maxScale);
    for (let col = 0; col < 3; col++) {
      let piv = col;
      let best = Math.abs(M[col][col]);
      for (let r = col + 1; r < 3; r++) {
        if (Math.abs(M[r][col]) > best) {
          best = Math.abs(M[r][col]);
          piv = r;
        }
      }
      if (best <= tol) return null;
      if (piv !== col) {
        [M[col], M[piv]] = [M[piv], M[col]];
        [rhs[col], rhs[piv]] = [rhs[piv], rhs[col]];
      }
      for (let r = col + 1; r < 3; r++) {
        const f = M[r][col] / M[col][col];
        M[r][col] = 0;
        for (let c = col + 1; c < 3; c++) M[r][c] -= f * M[col][c];
        rhs[r] -= f * rhs[col];
      }
    }
    const x = [0, 0, 0];
    for (let r = 2; r >= 0; r--) {
      if (Math.abs(M[r][r]) <= tol) return null;
      let s = rhs[r];
      for (let c = r + 1; c < 3; c++) s -= M[r][c] * x[c];
      x[r] = s / M[r][r];
    }
    return x;
  }

  function fitCircleJS(points) {
    if (points.length < 3) {
      return { ok: false, error: "At least 3 distinct non-collinear points are required to fit a circle." };
    }
    const n = points.length;
    const mx = points.reduce((acc, p) => acc + p.x, 0) / n;
    const my = points.reduce((acc, p) => acc + p.y, 0) / n;
    const scale = Math.sqrt(points.reduce((acc, p) => acc + (p.x - mx) ** 2 + (p.y - my) ** 2, 0) / n);
    if (scale <= 1e-9) return { ok: false, error: "Selected points are degenerate." };

    let suu = 0, svv = 0, suv = 0, su = 0, sv = 0, r0 = 0, r1 = 0, r2 = 0;
    for (const p of points) {
      const u = (p.x - mx) / scale;
      const v = (p.y - my) / scale;
      const z = u * u + v * v;
      suu += u * u;
      svv += v * v;
      suv += u * v;
      su += u;
      sv += v;
      r0 -= u * z;
      r1 -= v * z;
      r2 -= z;
    }
    const sol = solve3x3([[suu, suv, su], [suv, svv, sv], [su, sv, n]], [r0, r1, r2]);
    if (!sol) return { ok: false, error: "Selected points are collinear or ill-conditioned." };
    const [A, B, C] = sol;
    const radSq = 0.25 * (A * A + B * B) - C;
    if (radSq <= 1e-12 || Math.sqrt(radSq) > 1e5) {
      return { ok: false, error: "Selected points are nearly collinear (circle radius diverges)." };
    }
    const cx = mx + scale * (-0.5 * A);
    const cy = my + scale * (-0.5 * B);
    const r = scale * Math.sqrt(radSq);
    const rms = Math.sqrt(points.reduce((acc, p) => acc + (Math.hypot(p.x - cx, p.y - cy) - r) ** 2, 0) / n);
    return { ok: true, cx, cy, r, rms };
  }

  // --- Simulator 2: Problem 2 Best-Fit Circle ---
  const p2Canvas = document.getElementById("p2Canvas");
  const p2Ctx = p2Canvas.getContext("2d");
  const p2State = { ...buildGridPoints(p2Canvas.width), fit: null, error: "" };

  function renderP2() {
    drawGridBase(p2Ctx, p2Canvas.width, p2State.pts, p2State.spacing);
    if (p2State.fit) {
      p2Ctx.strokeStyle = "#3b82f6";
      p2Ctx.lineWidth = 2.6;
      p2Ctx.beginPath();
      p2Ctx.arc(p2State.fit.cx, p2State.fit.cy, p2State.fit.r, 0, Math.PI * 2);
      p2Ctx.stroke();
    }
    const selCount = p2State.pts.filter((p) => p.selected).length;
    document.getElementById("p2Count").textContent = `${selCount} / 400`;
    document.getElementById("p2Center").textContent = p2State.fit ? `(${p2State.fit.cx.toFixed(1)}, ${p2State.fit.cy.toFixed(1)})` : "—";
    document.getElementById("p2Radius").textContent = p2State.fit ? `${p2State.fit.r.toFixed(2)} px` : "—";
    document.getElementById("p2Rms").textContent = p2State.fit ? `${p2State.fit.rms.toFixed(2)} px` : "—";

    const errBox = document.getElementById("p2ErrorBox");
    if (p2State.error) {
      errBox.textContent = p2State.error;
      errBox.classList.remove("hidden");
    } else {
      errBox.classList.add("hidden");
    }
  }

  function toggleClosest(state, canvas, evt) {
    const pos = getCanvasCoords(canvas, evt);
    const threshSq = (state.spacing * 0.45) ** 2;
    let best = -1;
    let bestD2 = Infinity;
    state.pts.forEach((p, i) => {
      const d2 = (p.x - pos.x) ** 2 + (p.y - pos.y) ** 2;
      if (d2 < bestD2) {
        bestD2 = d2;
        best = i;
      }
    });
    if (best >= 0 && bestD2 <= threshSq) {
      state.pts[best].selected = !state.pts[best].selected;
      state.error = "";
      return true;
    }
    return false;
  }

  p2Canvas.addEventListener("click", (e) => {
    if (toggleClosest(p2State, p2Canvas, e)) renderP2();
  });

  document.getElementById("p2FitBtn").addEventListener("click", () => {
    const res = fitCircleJS(p2State.pts.filter((p) => p.selected));
    if (res.ok) {
      p2State.fit = res;
      p2State.error = "";
    } else {
      p2State.fit = null;
      p2State.error = res.error;
    }
    renderP2();
  });

  document.getElementById("p2PresetCircleBtn").addEventListener("click", () => {
    p2State.pts.forEach((p) => { p.selected = false; });
    [[4,9],[4,10],[5,7],[5,12],[7,5],[7,14],[9,4],[10,4],[9,15],[10,15],[12,5],[12,14],[14,7],[14,12],[15,9],[15,10]].forEach(([r, c]) => {
      p2State.pts[r * COLS + c].selected = true;
    });
    p2State.fit = fitCircleJS(p2State.pts.filter((p) => p.selected));
    p2State.error = "";
    renderP2();
  });

  document.getElementById("p2PresetCollinearBtn").addEventListener("click", () => {
    p2State.pts.forEach((p) => { p.selected = false; });
    [[5,5],[5,8],[5,11],[5,14]].forEach(([r, c]) => { p2State.pts[r * COLS + c].selected = true; });
    const res = fitCircleJS(p2State.pts.filter((p) => p.selected));
    p2State.fit = null;
    p2State.error = res.error;
    renderP2();
  });

  document.getElementById("p2ClearBtn").addEventListener("click", () => {
    p2State.pts.forEach((p) => { p.selected = false; });
    p2State.fit = null;
    p2State.error = "";
    renderP2();
  });

  // --- Simulator 3: Extra Credit Best-Fit Ellipse ---
  const eCanvas = document.getElementById("eCanvas");
  const eCtx = eCanvas.getContext("2d");
  const eState = { ...buildGridPoints(eCanvas.width), fit: null, error: "" };

  function invert3x3(M) {
    const A = M.map((r) => r.slice());
    const I = [[1,0,0],[0,1,0],[0,0,1]];
    let scale = 0;
    for (let r = 0; r < 3; r++) for (let c = 0; c < 3; c++) scale = Math.max(scale, Math.abs(A[r][c]));
    const tol = 1e-10 * Math.max(1, scale);
    for (let col = 0; col < 3; col++) {
      let piv = col;
      for (let r = col + 1; r < 3; r++) if (Math.abs(A[r][col]) > Math.abs(A[piv][col])) piv = r;
      if (Math.abs(A[piv][col]) <= tol) return null;
      [A[col], A[piv]] = [A[piv], A[col]];
      [I[col], I[piv]] = [I[piv], I[col]];
      const div = A[col][col];
      for (let j = 0; j < 3; j++) { A[col][j] /= div; I[col][j] /= div; }
      for (let r = 0; r < 3; r++) {
        if (r === col) continue;
        const f = A[r][col];
        for (let j = 0; j < 3; j++) { A[r][j] -= f * A[col][j]; I[r][j] -= f * I[col][j]; }
      }
    }
    return I;
  }

  function mm3(A, B) {
    return A.map((row, i) => [0,1,2].map((j) => A[i][0]*B[0][j] + A[i][1]*B[1][j] + A[i][2]*B[2][j]));
  }
  function mv3(A, v) {
    return [0,1,2].map((i) => A[i][0]*v[0] + A[i][1]*v[1] + A[i][2]*v[2]);
  }

  function fitEllipseJS(points) {
    if (points.length < 5) {
      return { ok: false, error: "At least 5 distinct non-collinear points are required to fit an ellipse." };
    }
    const n = points.length;
    const mx = points.reduce((acc, p) => acc + p.x, 0) / n;
    const my = points.reduce((acc, p) => acc + p.y, 0) / n;
    const scale = Math.sqrt(points.reduce((acc, p) => acc + (p.x - mx) ** 2 + (p.y - my) ** 2, 0) / n);
    if (scale <= 1e-9) return { ok: false, error: "Selected points are degenerate." };

    const nuv = points.map((p) => [(p.x - mx) / scale, (p.y - my) / scale]);
    const S1 = [[0,0,0],[0,0,0],[0,0,0]];
    const S2 = [[0,0,0],[0,0,0],[0,0,0]];
    const S3 = [[0,0,0],[0,0,0],[0,0,0]];
    for (const [u, v] of nuv) {
      const d1 = [u*u, u*v, v*v];
      const d2 = [u, v, 1];
      for (let r = 0; r < 3; r++) {
        for (let c = 0; c < 3; c++) {
          S1[r][c] += d1[r]*d1[c];
          S2[r][c] += d1[r]*d2[c];
          S3[r][c] += d2[r]*d2[c];
        }
      }
    }
    const S3Inv = invert3x3(S3);
    if (!S3Inv) return { ok: false, error: "Selected points are collinear; cannot fit an ellipse." };
    const S2T = [0,1,2].map((r) => [0,1,2].map((c) => S2[c][r]));
    const T = mm3(S3Inv, S2T).map((row) => row.map((x) => -x));
    const S2ProdT = mm3(S2, T);
    const M0 = S1.map((row, r) => row.map((val, c) => val + S2ProdT[r][c]));
    const M = mm3([[0,0,0.5],[0,-1,0],[0.5,0,0]], M0);

    const tr = M[0][0] + M[1][1] + M[2][2];
    const M2 = mm3(M, M);
    const qCoef = 0.5 * (tr*tr - (M2[0][0] + M2[1][1] + M2[2][2]));
    const det = M[0][0]*(M[1][1]*M[2][2]-M[1][2]*M[2][1]) - M[0][1]*(M[1][0]*M[2][2]-M[1][2]*M[2][0]) + M[0][2]*(M[1][0]*M[2][1]-M[1][1]*M[2][0]);
    const a1 = -tr, a2 = qCoef, a3 = -det;
    const p = a2 - (a1*a1)/3;
    const q = (2*a1*a1*a1)/27 - (a1*a2)/3 + a3;
    const discCub = (q*q)/4 + (p*p*p)/27;
    const shift = -a1/3;
    let roots = [];
    if (discCub <= 1e-12) {
      if (Math.abs(p) < 1e-14) roots = [shift];
      else {
        const rr = Math.sqrt(Math.max(0, -(p*p*p)/27));
        const cosVal = Math.max(-1, Math.min(1, rr > 1e-15 ? -q/(2*rr) : 1));
        const phi = Math.acos(cosVal);
        const m = 2 * Math.cbrt(rr);
        roots = [0,1,2].map((k) => m * Math.cos((phi + 2*Math.PI*k)/3) + shift);
      }
    } else {
      const sd = Math.sqrt(discCub);
      roots = [Math.cbrt(-0.5*q + sd) + Math.cbrt(-0.5*q - sd) + shift];
    }

    let bestA1 = null;
    let bestCost = Infinity;
    for (const lam of roots) {
      const A = M.map((row, r) => row.map((val, c) => val - (r === c ? lam : 0)));
      let cand = [1,0,0];
      let bestRes = Infinity;
      for (const [i, j] of [[0,1],[0,2],[1,2]]) {
        const cx = A[i][1]*A[j][2] - A[i][2]*A[j][1];
        const cy = A[i][2]*A[j][0] - A[i][0]*A[j][2];
        const cz = A[i][0]*A[j][1] - A[i][1]*A[j][0];
        const nm = Math.hypot(cx, cy, cz);
        if (nm > 1e-12) {
          const v = [cx/nm, cy/nm, cz/nm];
          const av = mv3(A, v);
          const res = Math.hypot(...av);
          if (res < bestRes) { bestRes = res; cand = v; }
        }
      }
      if (4*cand[0]*cand[2] - cand[1]*cand[1] > 1e-10) {
        const M0v = mv3(M0, cand);
        const cost = cand[0]*M0v[0] + cand[1]*M0v[1] + cand[2]*M0v[2];
        if (cost < bestCost) { bestCost = cost; bestA1 = cand; }
      }
    }
    if (!bestA1) return { ok: false, error: "Point distribution does not form a valid ellipse." };

    const [a, b, c] = bestA1;
    const [d, e, f] = mv3(T, bestA1);
    const disc = b*b - 4*a*c;
    if (disc >= -1e-10) return { ok: false, error: "Fitted conic is not an ellipse." };
    const u0 = (2*c*d - b*e) / disc;
    const v0 = (2*a*e - b*d) / disc;
    const num = 2*(a*e*e + c*d*d - b*d*e + disc*f);
    const rt = Math.sqrt((a-c)*(a-c) + b*b);
    const s1 = num / (disc * (rt - (a+c)));
    const s2 = num / (disc * (-rt - (a+c)));
    if (s1 <= 1e-12 || s2 <= 1e-12) return { ok: false, error: "Fitted ellipse has degenerate semi-axes." };
    const [sa, sb] = [Math.sqrt(s1), Math.sqrt(s2)].sort((x, y) => y - x);

    const t0 = 0.5 * Math.atan2(b, a - c);
    const t1 = t0 + 0.5 * Math.PI;
    const evalErr = (ang) => nuv.reduce((acc, [u, v]) => {
      const dx = u - u0, dy = v - v0;
      const lx = dx*Math.cos(ang) + dy*Math.sin(ang);
      const ly = -dx*Math.sin(ang) + dy*Math.cos(ang);
      const err = (lx*lx)/(sa*sa) + (ly*ly)/(sb*sb) - 1;
      return acc + err*err;
    }, 0);
    const angle = evalErr(t0) <= evalErr(t1) ? t0 : t1;
    return { ok: true, cx: mx + scale*u0, cy: my + scale*v0, sa: scale*sa, sb: scale*sb, angle };
  }

  function renderE() {
    drawGridBase(eCtx, eCanvas.width, eState.pts, eState.spacing);
    if (eState.fit) {
      eCtx.strokeStyle = "#22c55e";
      eCtx.lineWidth = 2.6;
      eCtx.beginPath();
      eCtx.ellipse(eState.fit.cx, eState.fit.cy, eState.fit.sa, eState.fit.sb, eState.fit.angle, 0, Math.PI * 2);
      eCtx.stroke();
    }
    const selCount = eState.pts.filter((p) => p.selected).length;
    document.getElementById("eCount").textContent = `${selCount} / 400`;
    document.getElementById("eCenter").textContent = eState.fit ? `(${eState.fit.cx.toFixed(1)}, ${eState.fit.cy.toFixed(1)})` : "—";
    document.getElementById("eMajor").textContent = eState.fit ? `${eState.fit.sa.toFixed(1)} px` : "—";
    document.getElementById("eMinor").textContent = eState.fit ? `${eState.fit.sb.toFixed(1)} px` : "—";
    document.getElementById("eAngle").textContent = eState.fit ? `${(eState.fit.angle * 180 / Math.PI).toFixed(1)} deg` : "—";

    const errBox = document.getElementById("eErrorBox");
    if (eState.error) {
      errBox.textContent = eState.error;
      errBox.classList.remove("hidden");
    } else {
      errBox.classList.add("hidden");
    }
  }

  eCanvas.addEventListener("click", (e) => {
    if (toggleClosest(eState, eCanvas, e)) renderE();
  });

  document.getElementById("eFitBtn").addEventListener("click", () => {
    const res = fitEllipseJS(eState.pts.filter((p) => p.selected));
    if (res.ok) {
      eState.fit = res;
      eState.error = "";
    } else {
      eState.fit = null;
      eState.error = res.error;
    }
    renderE();
  });

  document.getElementById("ePresetBtn").addEventListener("click", () => {
    eState.pts.forEach((p) => { p.selected = false; });
    [[4,12],[4,14],[5,10],[6,16],[7,7],[8,16],[10,5],[11,14],[12,4],[13,12],[14,4],[15,9],[15,6]].forEach(([r, c]) => {
      eState.pts[r * COLS + c].selected = true;
    });
    eState.fit = fitEllipseJS(eState.pts.filter((p) => p.selected));
    eState.error = "";
    renderE();
  });

  document.getElementById("eClearBtn").addEventListener("click", () => {
    eState.pts.forEach((p) => { p.selected = false; });
    eState.fit = null;
    eState.error = "";
    renderE();
  });

  // Initial draw for all 3 canvases
  renderP1();
  renderP2();
  renderE();
})();
