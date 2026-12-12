/* ==========================================================
   Main menu controller
   ========================================================== */
(function () {
  const $ = (s, r = document) => r.querySelector(s);
  const $$ = (s, r = document) => [...r.querySelectorAll(s)];
  const A = window.GameAudio, FX = window.FX;
  const stage = $("#stage");

  /* ---------- Keeps (cursor sets) ---------- */
  const KEEPS = [
    { id: "warlock",  name: "قلعة الورلوك",   desc: "سحر الظلال والدم والطقوس المحرّمة", glow: "rgba(220,40,90,.55)",  trail: [255, 70, 120] },
    { id: "necro",    name: "قلعة الموتى",    desc: "جيوش لا تموت ونبوءات العظام",       glow: "rgba(200,170,110,.5)", trail: [255, 200, 120] },
    { id: "sorcerer", name: "قلعة السحالي",   desc: "أفاعٍ وسموم وسحر المستنقعات",        glow: "rgba(60,220,140,.5)",  trail: [90, 255, 160] },
    { id: "summoner", name: "قلعة المستدعي",  desc: "بوابات النجوم واستدعاء الكائنات",    glow: "rgba(150,110,255,.55)", trail: [170, 140, 255] },
    { id: "wizard",   name: "قلعة الساحر",    desc: "الجليد والبرق وحكمة الكتب القديمة",  glow: "rgba(110,200,255,.55)", trail: [130, 210, 255] },
  ];

  /* ---------- Settings (persisted) ---------- */
  const DEFAULTS = { music: 60, sfx: 80, video: true, fx: true, intro: true, cursor: "warlock", muted: false, track: 0 };
  let S = { ...DEFAULTS };
  try { S = { ...DEFAULTS, ...JSON.parse(localStorage.getItem("mok-settings") || "{}") }; } catch (e) {}
  const save = () => { try { localStorage.setItem("mok-settings", JSON.stringify(S)); } catch (e) {} };

  function applyCursor(id) {
    KEEPS.forEach(k => document.body.classList.remove("cursor-" + k.id));
    document.body.classList.add("cursor-" + id);
    const k = KEEPS.find(k => k.id === id) || KEEPS[0];
    FX.setTrailColor(k.trail);
    $$(".cursor-opt").forEach(b => b.classList.toggle("selected", b.dataset.id === id));
  }

  /* ---------- Stage scaling ---------- */
  function fit() {
    const s = Math.min(innerWidth / 1920, innerHeight / 1080);
    document.documentElement.style.setProperty("--scale", s);
  }
  addEventListener("resize", fit); fit();

  /* ---------- Screens + portal transition ---------- */
  let current = "splash", busy = false;
  function show(id) {
    $$(".screen").forEach(s => s.classList.toggle("active", s.id === "screen-" + id));
    current = id;
  }
  function go(id, ev) {
    if (busy || id === current) return;
    busy = true;
    const portal = $("#portal");
    if (ev && ev.clientX != null) {
      const r = stage.getBoundingClientRect();
      portal.style.setProperty("--cx", ((ev.clientX - r.left) / r.width * 100) + "%");
      portal.style.setProperty("--cy", ((ev.clientY - r.top) / r.height * 100) + "%");
    }
    A.play("portal");
    portal.className = "portal in";
    setTimeout(() => {
      show(id);
      document.body.classList.add("shake"); setTimeout(() => document.body.classList.remove("shake"), 450);
      portal.className = "portal out";
      setTimeout(() => { portal.className = "portal"; busy = false; }, 700);
    }, 560);
  }

  /* ---------- Splash -> intro -> menu ---------- */
  const introVideo = $("#introVideo");
  function enterGame(ev) {
    if (current !== "splash" || busy) return;
    A.init();
    A.setMusicVolume(S.music / 100); A.setSfxVolume(S.sfx / 100); A.setMuted(S.muted); A.setTrack(S.track);
    A.play("start");
    FX.burst(ev.clientX, ev.clientY, 90, null, 420);
    if (S.intro) {
      go("intro", ev);
      setTimeout(() => { introVideo.currentTime = 0; introVideo.volume = S.sfx / 100; introVideo.play().catch(() => finishIntro()); }, 600);
    } else {
      go("menu", ev); setTimeout(() => A.startMusic(), 500);
    }
  }
  function finishIntro() {
    if (current !== "intro") return;
    introVideo.pause();
    go("menu");
    setTimeout(() => A.startMusic(), 400);
  }
  $("#screen-splash").addEventListener("click", enterGame);
  addEventListener("keydown", e => {
    if (current === "splash" && (e.key === "Enter" || e.key === " ")) enterGame({ clientX: innerWidth / 2, clientY: innerHeight / 2 });
    else if (current === "intro" && (e.key === "Escape" || e.key === "Enter" || e.key === " ")) finishIntro();
    else if (e.key === "Escape") closePanels();
  });
  introVideo.addEventListener("ended", finishIntro);
  $("#skipIntro").addEventListener("click", e => { e.stopPropagation(); finishIntro(); });

  /* ---------- Background video / parallax / lightning ---------- */
  const bgVideo = $("#bgVideo");
  function applyVideo() {
    if (S.video) { bgVideo.play().then(() => bgVideo.classList.add("on")).catch(() => {}); }
    else { bgVideo.classList.remove("on"); bgVideo.pause(); }
  }
  applyVideo();
  const bgLayer = $("#bgLayer");
  addEventListener("pointermove", e => {
    const nx = e.clientX / innerWidth - .5, ny = e.clientY / innerHeight - .5;
    bgLayer.style.setProperty("--px", (-nx * 24) + "px");
    bgLayer.style.setProperty("--py", (-ny * 16) + "px");
    if (S.fx) FX.trail(e.clientX, e.clientY);
  });
  function lightning() {
    if (current === "menu" || current === "splash") {
      const l = $("#lightning"); l.classList.remove("flash"); void l.offsetWidth; l.classList.add("flash");
      setTimeout(() => A.play("thunder"), 250 + Math.random() * 500);
    }
    setTimeout(lightning, 14000 + Math.random() * 16000);
  }
  setTimeout(lightning, 9000);

  /* ---------- Tooltips on "!" coins ---------- */
  const tip = $("#tooltip");
  let tipTimer;
  function stagePoint(clientX, clientY) {
    const r = stage.getBoundingClientRect(), s = r.width / 1920;
    return [(clientX - r.left) / s, (clientY - r.top) / s];
  }
  document.addEventListener("pointerover", e => {
    const el = e.target.closest("[data-tip]");
    if (!el || el.contains(e.relatedTarget)) return;
    if (el.matches("button, .avatar-medal")) A.play("hover");
    clearTimeout(tipTimer);
    tipTimer = setTimeout(() => {
      tip.textContent = el.dataset.tip;
      const r = el.getBoundingClientRect();
      let [x, y] = stagePoint(r.left + r.width / 2, r.bottom);
      tip.classList.add("show");
      const tw = tip.offsetWidth, th = tip.offsetHeight;
      x = Math.max(20, Math.min(1900 - tw, x - tw / 2));
      y = y + 14; if (y + th > 1060) { const [, top] = stagePoint(0, r.top); y = top - th - 14; }
      if (el.closest(".main-menu")) { const [lx, ly] = stagePoint(r.left, r.top + r.height / 2); x = lx - tw - 20; y = ly - th / 2; }
      tip.style.left = x + "px"; tip.style.top = y + "px";
    }, 280);
  });
  document.addEventListener("pointerout", e => {
    const el = e.target.closest("[data-tip]");
    if (!el || el.contains(e.relatedTarget)) return;
    clearTimeout(tipTimer); tip.classList.remove("show");
  });
  // Hover sound for non-tip buttons
  document.addEventListener("pointerover", e => {
    const el = e.target.closest(".gold-btn, .keep, .side-tab, .cursor-opt, .close-x, .mini, .skip-btn");
    if (el && !el.contains(e.relatedTarget)) A.play("hover");
  });

  /* ---------- Toast ---------- */
  let toastT;
  function toast(msg) { const t = $("#toast"); t.textContent = msg; t.classList.add("show"); clearTimeout(toastT); toastT = setTimeout(() => t.classList.remove("show"), 2200); }

  /* ---------- Panels ---------- */
  function openPanel(id) {
    closePanels(true);
    $("#overlay").classList.add("show");
    $("#panel-" + id).classList.add("show");
    A.play("open"); A.duck(false);
    tip.classList.remove("show");
  }
  function closePanels(silent) {
    const open = $$(".panel.show");
    if (!open.length) return;
    open.forEach(p => p.classList.remove("show"));
    $("#overlay").classList.remove("show");
    if (!silent) A.play("close");
  }
  $("#overlay").addEventListener("click", () => closePanels());

  /* ---------- Click handling ---------- */
  let soonTitle = "";
  stage.addEventListener("click", e => {
    const btn = e.target.closest("button");
    if (!btn || current === "splash") return;
    if (!btn.matches(".side-tab, .keep")) A.play("click");
    FX.burst(e.clientX, e.clientY, 28);
    const action = btn.dataset.action;
    switch (action) {
      case "music": toggleMusic(); break;
      case "mail": openPanel("mail"); setMailTab("inbox"); break;
      case "settings": openPanel("settings"); break;
      case "help": toast("مرّر المؤشر فوق أي أيقونة لمعرفة وظيفتها"); document.body.classList.add("help-mode"); break;
      case "language": toast("العربية ✓  — لغات أخرى قريبًا"); break;
      case "exit": openPanel("confirm"); break;
      case "confirm-exit": closePanels(true); A.play("thunder"); toast("وداعًا أيها الملك… (في نسخة المتصفح لا يمكن إغلاق النافذة)"); break;
      case "close": closePanels(); break;
      case "adventure": go("keeps", e); break;
      case "start-adventure": toast("⚔ تبدأ المغامرة قريبًا من " + (KEEPS.find(k => k.id === S.cursor) || KEEPS[0]).name); break;
      case "soon": $("#soonTitle").textContent = btn.dataset.title || "قريبًا"; go("soon", e); break;
      case "back": go("menu", e); break;
      case "mail-back": setMailTab(mailTab); break;
    }
  });

  /* ---------- Music toggle ---------- */
  const musicBtn = $("#musicBtn");
  function toggleMusic() {
    S.muted = !S.muted; save();
    A.setMuted(S.muted);
    musicBtn.classList.toggle("muted", S.muted);
    toast(S.muted ? "الموسيقى متوقفة" : "الموسيقى تعمل ♫");
  }
  musicBtn.classList.toggle("muted", S.muted);

  /* ---------- Now playing ---------- */
  A.onTrack((t, i) => {
    S.track = i; save();
    $("#npTitle").textContent = t.title; $("#trackName").textContent = t.title;
    const np = $("#nowPlaying"); np.classList.add("show");
    clearTimeout(np._t); np._t = setTimeout(() => np.classList.remove("show"), 6000);
  });
  $("#trackName").textContent = A.TRACKS[S.track].title;
  $("#trackNext").addEventListener("click", () => A.next());
  $("#trackPrev").addEventListener("click", () => A.prev());

  /* ---------- Settings panel ---------- */
  function bindRange(id, key, fn) {
    const el = $("#" + id), out = $("#" + id + "Out");
    const upd = () => { el.style.setProperty("--v", el.value + "%"); out.textContent = el.value; };
    el.value = S[key]; upd();
    el.addEventListener("input", () => { S[key] = +el.value; upd(); fn(S[key] / 100); save(); });
    el.addEventListener("change", () => A.play("hover"));
  }
  bindRange("volMusic", "music", v => A.setMusicVolume(v));
  bindRange("volSfx", "sfx", v => A.setSfxVolume(v));
  function bindCheck(id, key, fn) {
    const el = $("#" + id); el.checked = S[key];
    el.addEventListener("change", () => { S[key] = el.checked; save(); A.play(el.checked ? "select" : "close"); fn && fn(el.checked); });
  }
  bindCheck("optVideo", "video", applyVideo);
  bindCheck("optFx", "fx", v => FX.setEnabled(v));
  bindCheck("optIntro", "intro");
  FX.setEnabled(S.fx);

  const picker = $("#cursorPicker");
  KEEPS.forEach(k => {
    const b = document.createElement("button");
    b.className = "cursor-opt"; b.dataset.id = k.id;
    b.innerHTML = `<img src="assets/img/cursors/${k.id}-pointer-lg.png" alt=""><span>${k.name}</span>`;
    b.addEventListener("click", () => { S.cursor = k.id; save(); applyCursor(k.id); A.play("select"); });
    picker.appendChild(b);
  });

  /* ---------- Keep select screen ---------- */
  const keepsEl = $("#keeps");
  KEEPS.forEach(k => {
    const b = document.createElement("button");
    b.className = "keep"; b.style.setProperty("--glow", k.glow);
    b.innerHTML = `<img src="assets/img/cursors/${k.id}-hover-lg.png" alt=""><h3>${k.name}</h3><p>${k.desc}</p>`;
    b.addEventListener("click", e => {
      S.cursor = k.id; save(); applyCursor(k.id);
      $$(".keep").forEach(x => x.classList.toggle("selected", x === b));
      A.play("select"); FX.burst(e.clientX, e.clientY, 60, k.trail, 380);
    });
    b.classList.toggle("selected", k.id === S.cursor);
    keepsEl.appendChild(b);
  });
  applyCursor(S.cursor);

  /* ---------- Mailbox ---------- */
  // Sample data so the panel can be tried out; replace with server data later.
  const INBOX = [
    { from: "مجلس المملكة", subject: "مكافأتك اليومية جاهزة!", text: "أيها الملك،\nلقد امتلأت خزائن القلعة. افتح المكافأة اليومية لتحصل على 500 قطعة ذهبية وجرعة سحرية.", read: false },
    { from: "تحالف التنين الأحمر", subject: "دعوة للانضمام إلى التحالف", text: "نحتاج قائدًا مثلك على الجبهة الشرقية. هل تقبل الانضمام إلينا قبل حصار الغد؟", read: false },
    { from: "الساحر الأعظم", subject: "تعويذة جديدة في المكتبة", text: "اكتشف علماء البرج تعويذة برق جديدة. زر المكتبة لتعلّمها.", read: false },
    { from: "قائد الحرس", subject: "تقرير المعركة الأخيرة", text: "انتصرنا في معركة الوادي. خسرنا 12 جنديًا وغنمنا 3 رايات.", read: true },
    { from: "Groupy Games", subject: "مرحبًا بك في Master of Monsters KING", text: "شكرًا لانضمامك! استعد لأعظم معارك الوحوش.", read: true },
  ];
  const SENT = [
    { from: "تحالف التنين الأحمر", subject: "نعم، سأنضم إليكم", text: "سأصل مع جيشي عند الفجر.", read: true },
    { from: "صديقي سيف", subject: "تحدي معركة", text: "هل أنت مستعد لمبارزة الليلة؟", read: false },
  ];
  let mailTab = "inbox";
  const tbody = $("#mailTable tbody");
  function renderMail() {
    const list = mailTab === "sent" ? SENT : INBOX;
    $("#mailWhoCol").textContent = mailTab === "sent" ? "إلى" : "إسم المرسل";
    $("#mailStatusCol").textContent = mailTab === "sent" ? "وصلت / لا" : "تم الفتح / لا";
    tbody.innerHTML = "";
    for (let i = 0; i < 7; i++) {
      const m = list[i], tr = document.createElement("tr");
      if (m) {
        tr.className = "mail-row" + (m.read ? "" : " unread");
        tr.innerHTML = `<td>${i + 1}</td><td></td><td></td><td><span class="dot${m.read ? " ok" : ""}"></span></td>`;
        tr.children[1].textContent = m.from; tr.children[2].textContent = m.subject;
        tr.addEventListener("click", () => openMail(m));
        tr.addEventListener("pointerenter", () => A.play("hover"));
      } else tr.innerHTML = `<td>${i + 1}</td><td></td><td></td><td></td>`;
      tbody.appendChild(tr);
    }
    updateBadge();
  }
  function openMail(m) {
    A.play("open");
    if (mailTab === "inbox") m.read = true;
    $("#mrFrom").textContent = m.from; $("#mrSubject").textContent = m.subject; $("#mrText").textContent = m.text;
    $("#mailTable").hidden = true; $("#mailCompose").hidden = true; $("#mailRead").hidden = false;
    updateBadge();
  }
  function setMailTab(tab) {
    mailTab = tab === "compose" ? mailTab : tab;
    $$(".side-tab").forEach(t => t.classList.toggle("active", t.dataset.mailtab === tab));
    $("#mailRead").hidden = true;
    const compose = tab === "compose";
    $("#mailCompose").hidden = !compose; $("#mailTable").hidden = compose;
    $("#mailTitle").textContent = compose ? "لوحة إنشاء رسائل" : tab === "sent" ? "لوحة إرسال الرسائل" : "لوحة صندوق الرسائل";
    if (!compose) renderMail();
  }
  $$(".side-tab").forEach(t => t.addEventListener("click", () => { A.play("select"); setMailTab(t.dataset.mailtab); }));
  $("#mailCompose").addEventListener("submit", e => {
    e.preventDefault();
    const f = e.target;
    SENT.unshift({ from: f.to.value, subject: f.subject.value, text: f.body.value, read: false });
    SENT.length = Math.min(SENT.length, 7);
    f.reset(); A.play("send"); toast("تم إرسال الرسالة ✉");
    setMailTab("sent");
  });
  function updateBadge() {
    const n = INBOX.filter(m => !m.read).length, b = $("#mailBadge");
    b.textContent = n || ""; b.dataset.count = n;
  }
  renderMail();
})();
