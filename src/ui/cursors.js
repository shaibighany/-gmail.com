/*
 * GameCursors: context-aware fantasy mouse cursors.
 *
 * Needs assets/cursors/cursors.css on the page. Plain script (works from file:// too):
 *   <link rel="stylesheet" href="assets/cursors/cursors.css">
 *   <script src="src/ui/cursors.js"></script>
 *   const cursors = GameCursors.create({ set: 'wizard', base: 'assets/cursors/' });
 *
 * In HTML, put data-cursor="attack" (or any context) on an element.
 * In a canvas game, call cursors.set('attack', canvas) when hovering an enemy, etc.
 */
(function (global) {
  'use strict';

  var SETS = ['wizard', 'lizardfolk', 'dead', 'summoner', 'warlock'];

  var CONTEXTS = [
    'default', 'busy', 'grab', 'cast', 'fortify', 'attack', 'attack-alt', 'defend',
    'spellbook', 'help', 'explore', 'target', 'move', 'resize-diag', 'resize-v'
  ];

  // What the cursor should be when hovering a given kind of thing in the game world.
  var HOVER_MAP = {
    enemy: 'attack',
    enemyRanged: 'attack-alt',
    ally: 'defend',
    ownUnit: 'grab',
    ownBuilding: 'fortify',
    tile: 'move',
    blocked: 'default',
    item: 'grab',
    spellTarget: 'target',
    spellArea: 'cast',
    library: 'spellbook',
    worldMap: 'explore',
    info: 'help',
    resizeCorner: 'resize-diag',
    resizeEdge: 'resize-v'
  };

  // Glow colour for the click flash, per faction.
  var GLOW = {
    wizard: '111, 211, 255',
    lizardfolk: '79, 224, 176',
    dead: '200, 170, 255',
    summoner: '140, 125, 255',
    warlock: '255, 59, 107'
  };

  function create(opts) {
    opts = opts || {};
    var root = opts.root || document.documentElement;
    var base = opts.base || 'assets/cursors/';
    var fx = opts.clickFx !== false;
    var current = null;
    var busyCount = 0;
    var preloaded = {};
    var fxLayer = null;

    function preload(set) {
      if (preloaded[set]) return;
      preloaded[set] = true;
      CONTEXTS.forEach(function (c) { new Image().src = base + set + '/' + c + '.png'; });
    }

    function setSet(set) {
      if (SETS.indexOf(set) < 0) throw new Error('Unknown cursor set: ' + set);
      preload(set);
      current = set;
      root.setAttribute('data-cursor-set', set);
      return api;
    }

    // Set the cursor context on an element (default: the whole page). 'default' or null clears it.
    function set(context, el) {
      el = el || root;
      if (!context || context === 'default') { el.removeAttribute('data-cursor'); return api; }
      if (CONTEXTS.indexOf(context) < 0) throw new Error('Unknown cursor context: ' + context);
      if (el.getAttribute('data-cursor') !== context) el.setAttribute('data-cursor', context);
      return api;
    }

    // Convenience for canvas games: cursors.hover('enemy', canvas)
    function hover(kind, el) { return set(HOVER_MAP[kind] || 'default', el); }

    // Show the busy cursor on the whole page while a promise runs.
    function whileBusy(promise) {
      busyCount++;
      root.setAttribute('data-busy', '');
      set('busy', document.body);
      var done = function () {
        if (--busyCount <= 0) { busyCount = 0; root.removeAttribute('data-busy'); set(null, document.body); }
      };
      return Promise.resolve(promise).then(function (v) { done(); return v; }, function (e) { done(); throw e; });
    }

    // A short magical flash where the player clicks.
    function onDown(e) {
      if (!fx || e.button !== 0) return;
      if (!fxLayer) {
        fxLayer = document.createElement('div');
        fxLayer.setAttribute('aria-hidden', 'true');
        fxLayer.style.cssText = 'position:fixed;inset:0;pointer-events:none;z-index:2147483647;overflow:hidden';
        document.body.appendChild(fxLayer);
      }
      var c = GLOW[current] || GLOW.wizard;
      var ring = document.createElement('div');
      ring.style.cssText =
        'position:absolute;left:' + e.clientX + 'px;top:' + e.clientY + 'px;width:10px;height:10px;' +
        'margin:-5px 0 0 -5px;border-radius:50%;' +
        'border:2px solid rgba(' + c + ',.95);' +
        'box-shadow:0 0 12px 3px rgba(' + c + ',.7), inset 0 0 8px rgba(' + c + ',.6);';
      fxLayer.appendChild(ring);
      var anim = ring.animate(
        [{ transform: 'scale(1)', opacity: 1 }, { transform: 'scale(5)', opacity: 0 }],
        { duration: 420, easing: 'cubic-bezier(.2,.7,.3,1)' }
      );
      anim.onfinish = function () { ring.remove(); };
    }

    var reduced = global.matchMedia && global.matchMedia('(prefers-reduced-motion: reduce)').matches;
    if (reduced) fx = false;
    document.addEventListener('pointerdown', onDown, true);

    var api = {
      sets: SETS.slice(),
      contexts: CONTEXTS.slice(),
      hoverMap: HOVER_MAP,
      setSet: setSet,
      getSet: function () { return current; },
      set: set,
      hover: hover,
      whileBusy: whileBusy,
      clickFx: function (on) { fx = !!on; return api; },
      destroy: function () {
        document.removeEventListener('pointerdown', onDown, true);
        root.removeAttribute('data-cursor-set');
        if (fxLayer) fxLayer.remove();
      }
    };
    setSet(opts.set || 'wizard');
    return api;
  }

  global.GameCursors = { create: create, SETS: SETS, CONTEXTS: CONTEXTS, HOVER_MAP: HOVER_MAP };
})(typeof window !== 'undefined' ? window : this);
