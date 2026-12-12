# مؤشرات الفأرة (Mouse cursors)

5 sets × 15 cursors, cut from the sheets in `_source/` by `tools/cut_cursors.py`
(background removed, AI watermark star removed, hotspots computed).

| set id | sheet | source file |
|---|---|---|
| `wizard` | قلعة الساحر — Wizard's Keep | `_source/wizard.png` |
| `lizardfolk` | قلعة السحالي — Lizardfolk Keep | `_source/sorcerer.png` |
| `dead` | قلعة الموتى — Castle of the Dead | `_source/necromancer.png` |
| `summoner` | قلعة المستدعي — Summoner Keep | `_source/summoner.jpeg` |
| `warlock` | قلعة الورلوك — Warlock Keep | `_source/daimyou.jpeg` |

Files per set: `<context>.png` (64px, used by CSS), `@32`, `@48`, `@128`, and `hd/<context>.png` (256px, for UI art).
Hotspots for every size are in `cursors.json`. Browsers cap CSS cursors at 128px.

Contexts: `default, busy, grab, cast, fortify, attack, attack-alt, defend, spellbook, help, explore, target, move, resize-diag, resize-v`.
(In the warlock and summoner sets the last two are potions, so they also suit a "use item" cursor.)

## Use (web)
```html
<link rel="stylesheet" href="assets/cursors/cursors.css">
<script src="src/ui/cursors.js"></script>
<script>
  const cursors = GameCursors.create({ set: 'warlock' });   // change faction: cursors.setSet('dead')
  cursors.hover('enemy', canvas);      // canvas games: enemy→attack, ally→defend, ownUnit→grab, tile→move …
  cursors.whileBusy(loadLevel());      // busy cursor while loading
</script>
<div data-cursor="spellbook">…</div>  <!-- HTML: any element -->
```
Open `cursors-demo.html` to try every cursor.

## Regenerate
```
pip install pillow numpy scipy
python3 tools/cut_cursors.py assets/cursors/_source assets/cursors
```
