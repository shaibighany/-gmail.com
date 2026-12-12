"""Cut cursor sprite sheets into transparent PNG cursors.
usage: python3 -I cut.py <src_dir> <out_dir>
"""
import sys, json, os
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SRC, OUT = sys.argv[1], sys.argv[2]

SHEETS = [  # id, file, Arabic title, English title, has watermark star
    ("wizard", "wizard.png", "قلعة الساحر", "Wizard's Keep", True),
    ("lizardfolk", "sorcerer.png", "قلعة السحالي", "Lizardfolk Keep", True),
    ("dead", "necromancer.png", "قلعة الموتى", "Castle of the Dead", True),
    ("summoner", "summoner.jpeg", "قلعة المستدعي", "Summoner Keep", True),
    ("warlock", "daimyou.jpeg", "قلعة الورلوك", "Warlock Keep", False),
]

# slot -> (context name, Arabic label, hotspot rule)
SLOTS = [
    ("default", "المؤشر الأساسي", "tl"),
    ("busy", "انتظار / تحميل", "center"),
    ("grab", "إمساك / تفاعل", "center"),
    ("cast", "إلقاء تعويذة", "center"),
    ("fortify", "تحصين / قبضة", "center"),
    ("attack", "هجوم", "tl"),
    ("attack-alt", "هجوم سريع / خنجر", "tl"),
    ("defend", "دفاع / درع", "center"),
    ("spellbook", "كتاب التعاويذ", "center"),
    ("help", "مساعدة", "tl"),
    ("explore", "استكشاف / الخريطة", "center"),
    ("target", "تصويب / تحديد هدف", "center"),
    ("move", "تحريك", "center"),
    ("resize-diag", "تغيير الحجم (قطري) / جرعة", "center"),
    ("resize-v", "تغيير الحجم (عمودي) / قارورة", "center"),
]
# per-sheet hotspot overrides (guesses from looking at the art)
OVERRIDES = {
    ("lizardfolk", 0): "br",   # claw tips point down-right
    ("summoner", 0): "br",     # ghost hand fingers point down-right
    ("warlock", 0): "bl",      # claw talons hang down-left
    ("dead", 2): "t",          # pointing index finger
    ("warlock", 9): "center",  # help is a vortex, not a question mark
}

SIZES = [32, 48, 64, 128]  # browsers cap CSS cursors at 128px; 32-64 is the safe range


def astroid(h, w, cx, cy, r):
    yy, xx = np.mgrid[0:h, 0:w]
    v = (np.abs(xx - cx) / r) ** (2 / 3) + (np.abs(yy - cy) / r) ** (2 / 3)
    # soft edge: 1 inside, fades to 0 over ~1.5px
    edge = 1.5 / r
    return np.clip((1 + edge - v) / (2 * edge), 0, 1)


def remove_star(img, bg):
    h, w = img.shape[:2]
    cx, cy, r = 966 / 1086 * w, 856 / 976 * h, 25.5 / 1086 * w
    cov = astroid(h, w, cx, cy, r)
    m = cov > 0.6
    # estimate watermark opacity from star pixels that sit on plain background
    lum = img[m].mean(1)
    plain = np.abs(img[m] - bg).max(1) < 60
    a = np.median((lum[plain] - bg.mean()) / (255 - bg.mean())) if plain.any() else 0.31
    a = float(np.clip(a, 0.15, 0.5))
    A = (cov * a)[..., None]
    out = np.clip((img - 255 * A) / (1 - A), 0, 255)
    # wipe the leftover anti-aliased rim wherever the star sat on plain background
    ring = astroid(h, w, cx, cy, r * 1.2) > 0
    plain = (np.abs(out - bg).max(2) < 55) & ring
    out[plain] = bg
    return out, a


def cut_sheet(sid, fname):
    img = np.array(Image.open(os.path.join(SRC, fname)).convert("RGB")).astype(float)
    h, w = img.shape[:2]
    bg = np.median(np.concatenate([img[:8].reshape(-1, 3), img[-8:].reshape(-1, 3),
                                   img[:, :8].reshape(-1, 3), img[:, -8:].reshape(-1, 3)]), axis=0)
    return img, bg


def matte(cell, bg):
    """Return RGBA float array for one cell with background removed."""
    d = np.abs(cell - bg).max(2)
    core = d > 30
    core = ndi.binary_closing(core, iterations=2)
    core = ndi.binary_fill_holes(core)
    core = ndi.binary_opening(core, iterations=1)
    lab, n = ndi.label(core)
    if n:
        sizes = ndi.sum(core, lab, range(1, n + 1))
        keep = np.isin(lab, 1 + np.nonzero(sizes >= max(80, sizes.max() * 0.01))[0])
    else:
        keep = core
    core = keep
    # colour-to-alpha (minimum alpha that explains the pixel over the gray bg) for glows / AA
    B = bg[None, None, :]
    up = np.where(cell > B, (cell - B) / (255 - B + 1e-6), 0)
    dn = np.where(cell < B, (B - cell) / (B + 1e-6), 0)
    a_c2a = np.maximum(up, dn).max(2)
    a_c2a = np.clip((a_c2a - 0.05) / 0.95, 0, 1)  # kill background noise / jpeg grain
    near = ndi.binary_dilation(core, iterations=22)
    a_c2a = a_c2a * near
    a_core = ndi.gaussian_filter(core.astype(float), 0.7)
    a_core = np.clip(a_core * 1.6 - 0.3, 0, 1)
    a = np.maximum(a_core, a_c2a)
    a = np.where(a < 0.04, 0, a)
    A = np.maximum(a, 1e-3)[..., None]
    F = (cell - B * (1 - A)) / A
    F = np.where(a[..., None] > 0, np.clip(F, 0, 255), 0)
    return np.dstack([F, a * 255]), core


def find_grid(img, bg):
    h, w = img.shape[:2]
    d = np.abs(img - bg).max(2) > 30
    d = ndi.binary_opening(d, iterations=2)
    top = int(h * 0.22)  # below the title banner
    rows = d[top:].sum(1)
    cols = d[top:].sum(0)

    def splits(prof, k, lo, hi):
        prof = ndi.uniform_filter1d(prof.astype(float), 9)
        n = len(prof)
        cuts = []
        for i in range(1, k):
            c = int(n * i / k)
            win = slice(max(0, c - n // (2 * k)), min(n, c + n // (2 * k)))
            seg = prof[win]
            mins = np.nonzero(seg == seg.min())[0]
            cuts.append(win.start + int(mins[len(mins) // 2]))
        return [lo] + [lo + c for c in cuts] + [hi]
    ys = splits(rows, 3, top, h)
    xs = splits(cols, 5, 0, w)
    return xs, ys


def hotspot(alpha, rule):
    ys, xs = np.nonzero(alpha > 0.5 * 255)
    if rule == "center":
        return (alpha.shape[1] - 1) / 2, (alpha.shape[0] - 1) / 2
    if rule == "tl":
        i = np.argmin(xs + ys)
    elif rule == "br":
        i = np.argmax(xs + ys)
    elif rule == "bl":
        i = np.argmax(ys - xs)
    elif rule == "t":
        i = np.argmin(ys)
    return float(xs[i]), float(ys[i])


def main():
    os.makedirs(OUT, exist_ok=True)
    manifest = {"sizes": SIZES, "contexts": [{"id": s[0], "label_ar": s[1]} for s in SLOTS], "sets": []}
    report = []
    for sid, fname, ar, en, star in SHEETS:
        img, bg = cut_sheet(sid, fname)
        if star:
            img, a = remove_star(img, bg)
            report.append(f"{sid}: removed watermark (opacity {a:.2f})")
        xs, ys = find_grid(img, bg)
        report.append(f"{sid}: grid x={xs} y={ys}")
        sdir = os.path.join(OUT, sid)
        os.makedirs(os.path.join(sdir, "hd"), exist_ok=True)
        entry = {"id": sid, "name_ar": ar, "name_en": en, "cursors": {}}
        for r in range(3):
            for c in range(5):
                slot = r * 5 + c
                cid, label, rule = SLOTS[slot]
                rule = OVERRIDES.get((sid, slot), rule)
                cell = img[ys[r]:ys[r + 1], xs[c]:xs[c + 1]]
                rgba, core = matte(cell, bg)
                # keep only stuff connected to the biggest object in the cell (drop neighbours' bleed)
                alpha = rgba[..., 3]
                yy, xx = np.nonzero(alpha > 0)
                y0, y1, x0, x1 = yy.min(), yy.max() + 1, xx.min(), xx.max() + 1
                crop = rgba[y0:y1, x0:x1]
                ch, cw = crop.shape[:2]
                side = int(max(ch, cw) * 1.04) + 2
                canvas = np.zeros((side, side, 4))
                oy, ox = (side - ch) // 2, (side - cw) // 2
                canvas[oy:oy + ch, ox:ox + cw] = crop
                hx, hy = hotspot(canvas[..., 3], rule)
                full = Image.fromarray(canvas.round().astype("uint8"), "RGBA")
                full.resize((256, 256), Image.LANCZOS).save(os.path.join(sdir, "hd", f"{cid}.png"), optimize=True)
                hs = {}
                for s in SIZES:
                    im = full.resize((s, s), Image.LANCZOS)
                    name = f"{cid}.png" if s == 64 else f"{cid}@{s}.png"
                    im.save(os.path.join(sdir, name), optimize=True)
                    hs[str(s)] = [int(round(hx * (s - 1) / (side - 1))), int(round(hy * (s - 1) / (side - 1)))]
                entry["cursors"][cid] = {"rule": rule, "hotspot": hs}
        manifest["sets"].append(entry)
    with open(os.path.join(OUT, "cursors.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
    write_css(manifest)
    print("\n".join(report))


FALLBACK = {"default": "auto", "busy": "progress", "grab": "pointer", "cast": "crosshair",
            "fortify": "pointer", "attack": "crosshair", "attack-alt": "crosshair", "defend": "pointer",
            "spellbook": "pointer", "help": "help", "explore": "pointer", "target": "crosshair",
            "move": "move", "resize-diag": "nwse-resize", "resize-v": "ns-resize"}


def write_css(manifest, size="64"):
    """Generate cursors.css: pick a set on <html data-cursor-set="..">, a context with data-cursor=".."."""
    out = ["/* Generated by tools/cut_cursors.py. Do not edit by hand. */"]
    for st in manifest["sets"]:
        sel = f'[data-cursor-set="{st["id"]}"]'
        if st is manifest["sets"][0]:
            sel = ":root, " + sel
        out.append(sel + " {")
        for cid, cur in st["cursors"].items():
            x, y = cur["hotspot"][size]
            out.append(f'  --cursor-{cid}: url("{st["id"]}/{cid}.png") {x} {y}, {FALLBACK[cid]};')
        out.append("}")
    out.append("html[data-cursor-set], html[data-cursor-set] body { cursor: var(--cursor-default); }")
    out.append("html[data-cursor-set] :is(a, button, [role=button], .clickable) { cursor: var(--cursor-grab); }")
    for ctx in manifest["contexts"]:
        cid = ctx["id"]
        out.append(f'html[data-cursor-set] [data-cursor="{cid}"] {{ cursor: var(--cursor-{cid}); }}')
    with open(os.path.join(OUT, "cursors.css"), "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")


main()
