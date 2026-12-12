/* ==========================================================
   Audio engine: music playlist + sound effects.
   Click uses the game's BUTTON.wav; the rest are synthesized
   with Web Audio so they need no extra files.
   ========================================================== */
(function () {
  const TRACKS = [
    { file: "02-sovereign-s-march.mp3", title: "Sovereign's March" },
    { file: "gold-and-ivory.mp3", title: "Gold and Ivory" },
    { file: "01-before-the-final-gambit.mp3", title: "Before the Final Gambit" },
    { file: "03-the-general-s-table.mp3", title: "The General's Table" },
    { file: "04-crown-of-the-fallen-lands.mp3", title: "Crown of the Fallen Lands" },
    { file: "05-sovereign-siege.mp3", title: "Sovereign Siege" },
    { file: "06-the-iron-mandate.mp3", title: "The Iron Mandate" },
    { file: "07-the-mapmaker-s-gambit.mp3", title: "The Mapmaker's Gambit" },
    { file: "08-the-sovereign-s-gambit.mp3", title: "The Sovereign's Gambit" },
    { file: "09-before-the-final-siege.mp3", title: "Before the Final Siege" },
    { file: "10-the-last-gambit.mp3", title: "The Last Gambit" },
  ];

  let ctx = null, master, sfxBus, musicBus, clickBuf = null, noiseBuf = null;
  const music = new Audio();
  music.preload = "auto";
  let trackIndex = 0, musicVol = 0.6, sfxVol = 0.8, muted = false, ducked = false;
  let onTrackChange = () => {};
  let lastHover = 0;

  function init() {
    if (ctx) { if (ctx.state === "suspended") ctx.resume(); return; }
    ctx = new (window.AudioContext || window.webkitAudioContext)();
    master = ctx.createGain(); master.connect(ctx.destination);
    const comp = ctx.createDynamicsCompressor(); comp.connect(master);
    sfxBus = ctx.createGain(); sfxBus.gain.value = sfxVol; sfxBus.connect(comp);
    musicBus = ctx.createGain(); musicBus.gain.value = 0; musicBus.connect(master);
    try { ctx.createMediaElementSource(music).connect(musicBus); } catch (e) { /* file:// fallback */ musicBus = null; }
    // white noise buffer for whooshes
    noiseBuf = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate);
    const d = noiseBuf.getChannelData(0);
    for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
    fetch("assets/audio/click.wav").then(r => r.arrayBuffer()).then(b => ctx.decodeAudioData(b)).then(b => clickBuf = b).catch(() => {});
    music.addEventListener("ended", () => next());
  }

  /* ---------- helpers ---------- */
  function env(g, t, a, peak, d) { g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(peak, t + a); g.gain.exponentialRampToValueAtTime(0.0001, t + a + d); }
  function tone(freq, type, t, a, peak, d, dest, detune = 0) {
    const o = ctx.createOscillator(), g = ctx.createGain();
    o.type = type; o.frequency.setValueAtTime(freq, t); o.detune.value = detune;
    env(g, t, a, peak, d); o.connect(g).connect(dest || sfxBus); o.start(t); o.stop(t + a + d + 0.05);
    return o;
  }
  function noise(t, dur, f0, f1, q, peak, type = "bandpass") {
    const s = ctx.createBufferSource(); s.buffer = noiseBuf;
    const f = ctx.createBiquadFilter(); f.type = type; f.Q.value = q;
    f.frequency.setValueAtTime(f0, t); f.frequency.exponentialRampToValueAtTime(f1, t + dur);
    const g = ctx.createGain(); env(g, t, dur * 0.35, peak, dur * 0.65);
    s.connect(f).connect(g).connect(sfxBus); s.start(t); s.stop(t + dur + 0.05);
  }

  /* ---------- sound effects ---------- */
  const SFX = {
    click() {
      const t = ctx.currentTime;
      if (clickBuf) { const s = ctx.createBufferSource(), g = ctx.createGain(); g.gain.value = 1.1; s.buffer = clickBuf; s.connect(g).connect(sfxBus); s.start(t); }
      // metallic "clink" layer
      tone(1760, "triangle", t, 0.003, 0.08, 0.18); tone(2637, "sine", t, 0.002, 0.05, 0.25);
    },
    hover() {
      const now = performance.now(); if (now - lastHover < 60) return; lastHover = now;
      const t = ctx.currentTime, base = [1046.5, 1174.7, 1318.5, 1568][Math.floor(Math.random() * 4)];
      tone(base, "sine", t, 0.005, 0.07, 0.35); tone(base * 2.01, "sine", t + 0.01, 0.005, 0.03, 0.3);
      noise(t, 0.12, 6000, 9000, 2, 0.02);
    },
    open() { // magical whoosh up + shimmer
      const t = ctx.currentTime; noise(t, 0.45, 300, 3500, 1.2, 0.35);
      [523.3, 659.3, 784, 1046.5].forEach((f, i) => tone(f, "sine", t + 0.08 + i * 0.05, 0.01, 0.06, 0.5));
    },
    close() { const t = ctx.currentTime; noise(t, 0.35, 3000, 250, 1.2, 0.3); tone(220, "sine", t + 0.05, 0.01, 0.12, 0.3); },
    portal() { // deep boom + rising swirl
      const t = ctx.currentTime;
      const o = ctx.createOscillator(), g = ctx.createGain(); o.type = "sine";
      o.frequency.setValueAtTime(110, t); o.frequency.exponentialRampToValueAtTime(32, t + 1.1);
      env(g, t, 0.02, 0.9, 1.2); o.connect(g).connect(sfxBus); o.start(t); o.stop(t + 1.3);
      noise(t, 0.9, 200, 5000, 0.8, 0.35); noise(t + 0.05, 1.4, 120, 60, 0.7, 0.4, "lowpass");
      [392, 587.3, 784, 1174.7].forEach((f, i) => tone(f, "triangle", t + 0.2 + i * 0.07, 0.01, 0.05, 0.9));
    },
    thunder() {
      const t = ctx.currentTime; noise(t, 2.6, 900, 70, 0.5, 0.45, "lowpass"); noise(t + 0.08, 0.35, 3000, 600, 0.7, 0.25);
    },
    start() { // splash press: heroic chord
      const t = ctx.currentTime;
      [130.8, 196, 261.6, 329.6, 392, 523.3].forEach((f, i) => { tone(f, "sawtooth", t + i * 0.02, 0.05, 0.05, 2.2, null, i * 3); tone(f, "sine", t, 0.02, 0.08, 2.4); });
      noise(t, 1.6, 150, 6000, 0.7, 0.3); this.portal();
    },
    select() { const t = ctx.currentTime; [659.3, 830.6, 987.8, 1318.5].forEach((f, i) => tone(f, "triangle", t + i * 0.06, 0.005, 0.08, 0.4)); },
    send() { const t = ctx.currentTime; noise(t, 0.5, 800, 6000, 1, 0.25); tone(880, "sine", t + 0.1, 0.01, 0.08, 0.4); tone(1318.5, "sine", t + 0.22, 0.01, 0.08, 0.5); },
    error() { const t = ctx.currentTime; tone(160, "square", t, 0.01, 0.05, 0.18); tone(120, "square", t + 0.12, 0.01, 0.05, 0.25); },
  };

  function play(name) { if (!ctx || !SFX[name]) return; if (ctx.state === "suspended") ctx.resume(); try { SFX[name](); } catch (e) {} }

  /* ---------- music ---------- */
  function applyMusicVol(fade = 0.8) {
    const target = muted ? 0 : musicVol * (ducked ? 0 : 1);
    if (musicBus) { const t = ctx.currentTime; musicBus.gain.cancelScheduledValues(t); musicBus.gain.setValueAtTime(musicBus.gain.value, t); musicBus.gain.linearRampToValueAtTime(target, t + fade); }
    else music.volume = target;
  }
  function load(i, autoplay = true) {
    trackIndex = (i + TRACKS.length) % TRACKS.length;
    music.src = "assets/audio/music/" + TRACKS[trackIndex].file;
    onTrackChange(TRACKS[trackIndex], trackIndex);
    if (autoplay) music.play().catch(() => {});
  }
  function next() { load(trackIndex + 1); }
  function prev() { load(trackIndex - 1); }
  function startMusic() { if (!music.src) load(trackIndex); else music.play().catch(() => {}); applyMusicVol(2.5); }

  window.GameAudio = {
    init, play, startMusic, next, prev, TRACKS,
    pauseMusic() { music.pause(); },
    duck(on) { ducked = on; if (ctx) applyMusicVol(on ? 0.4 : 1.5); },
    setMuted(m) { muted = m; if (ctx) applyMusicVol(0.5); },
    isMuted: () => muted,
    setMusicVolume(v) { musicVol = v; if (ctx) applyMusicVol(0.1); },
    setSfxVolume(v) { sfxVol = v; if (sfxBus) sfxBus.gain.value = v; },
    setTrack(i) { trackIndex = i; },
    onTrack(fn) { onTrackChange = fn; },
    current: () => TRACKS[trackIndex],
  };
})();
