/* ==========================================================
   Particle engine: rising embers, arcane motes, cursor trail,
   click bursts. One full-screen canvas, additive blending.
   ========================================================== */
(function () {
  const cv = document.getElementById("fx");
  const g = cv.getContext("2d");
  let W = 0, H = 0, dpr = 1, enabled = true, last = performance.now();
  const P = [];
  const MAX = 700;
  let ambient = true;
  let trailColor = [255, 190, 90];

  function resize() {
    dpr = Math.min(window.devicePixelRatio || 1, 2);
    W = innerWidth; H = innerHeight;
    cv.width = W * dpr; cv.height = H * dpr;
    g.setTransform(dpr, 0, 0, dpr, 0, 0);
  }
  addEventListener("resize", resize); resize();

  function add(p) { if (P.length < MAX) P.push(p); }

  function ember() {
    add({ x: Math.random() * W, y: H + 10, vx: (Math.random() - .5) * 20, vy: -(30 + Math.random() * 70),
      life: 0, max: 5 + Math.random() * 6, r: 1 + Math.random() * 2.4, wob: Math.random() * 6, kind: "ember",
      c: Math.random() < .8 ? [255, 120 + Math.random() * 90, 30] : [255, 220, 140] });
  }
  function mote() {
    const pal = [[120, 210, 255], [170, 130, 255], [110, 255, 220]];
    add({ x: Math.random() * W, y: H * (.35 + Math.random() * .65), vx: (Math.random() - .5) * 12, vy: -(5 + Math.random() * 15),
      life: 0, max: 4 + Math.random() * 5, r: 1.2 + Math.random() * 2, wob: Math.random() * 6, kind: "mote", c: pal[Math.floor(Math.random() * 3)] });
  }

  function burst(x, y, n = 40, color, speed = 260) {
    for (let i = 0; i < n; i++) {
      const a = Math.random() * Math.PI * 2, s = speed * (.3 + Math.random() * .7);
      const c = color || (Math.random() < .5 ? [255, 210, 110] : [255, 140, 40]);
      add({ x, y, vx: Math.cos(a) * s, vy: Math.sin(a) * s, life: 0, max: .5 + Math.random() * .7, r: 1.2 + Math.random() * 2.6, kind: "spark", c, drag: 3.2, grav: 160 });
    }
    add({ x, y, life: 0, max: .55, r: 6, kind: "ring", c: color || [255, 210, 120] });
  }

  function trail(x, y) {
    if (!enabled) return;
    for (let i = 0; i < 2; i++)
      add({ x: x + (Math.random() - .5) * 6, y: y + (Math.random() - .5) * 6, vx: (Math.random() - .5) * 30, vy: (Math.random() - .5) * 30 + 10,
        life: 0, max: .45 + Math.random() * .4, r: .8 + Math.random() * 1.8, kind: "spark", c: trailColor, drag: 2, grav: 40 });
  }

  function frame(now) {
    const dt = Math.min(.05, (now - last) / 1000); last = now;
    g.clearRect(0, 0, W, H);
    if (enabled && ambient) {
      if (Math.random() < 0.55) ember();
      if (Math.random() < 0.25) mote();
    }
    g.globalCompositeOperation = "lighter";
    for (let i = P.length - 1; i >= 0; i--) {
      const p = P[i];
      p.life += dt;
      const t = p.life / p.max;
      if (t >= 1) { P.splice(i, 1); continue; }
      if (p.kind === "ring") {
        const r = p.r + t * 90;
        g.strokeStyle = `rgba(${p.c[0]},${p.c[1]},${p.c[2]},${(1 - t) * .8})`;
        g.lineWidth = 3 * (1 - t) + .5;
        g.beginPath(); g.arc(p.x, p.y, r, 0, Math.PI * 2); g.stroke();
        continue;
      }
      if (p.drag) { p.vx -= p.vx * p.drag * dt; p.vy -= p.vy * p.drag * dt; }
      if (p.grav) p.vy += p.grav * dt;
      if (p.wob !== undefined) p.vx += Math.sin(now / 600 + p.wob) * 8 * dt;
      p.x += p.vx * dt; p.y += p.vy * dt;
      const a = p.kind === "spark" ? (1 - t) : Math.sin(t * Math.PI) * (p.kind === "mote" ? .7 : .9);
      const flick = p.kind === "ember" ? .7 + Math.random() * .3 : 1;
      const r = p.r * (p.kind === "spark" ? (1 - t * .5) : 1);
      const grd = g.createRadialGradient(p.x, p.y, 0, p.x, p.y, r * 4);
      grd.addColorStop(0, `rgba(${p.c[0]},${p.c[1]},${p.c[2]},${a * flick})`);
      grd.addColorStop(.25, `rgba(${p.c[0]},${p.c[1]},${p.c[2]},${a * flick * .5})`);
      grd.addColorStop(1, `rgba(${p.c[0]},${p.c[1]},${p.c[2]},0)`);
      g.fillStyle = grd;
      g.fillRect(p.x - r * 4, p.y - r * 4, r * 8, r * 8);
    }
    g.globalCompositeOperation = "source-over";
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);

  window.FX = {
    burst, trail,
    setEnabled(v) { enabled = v; if (!v) P.length = 0; },
    setAmbient(v) { ambient = v; },
    setTrailColor(c) { trailColor = c; },
  };
})();
