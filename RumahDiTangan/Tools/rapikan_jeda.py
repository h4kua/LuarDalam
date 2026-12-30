"""Merapikan jeda di dalam rekaman kalimat: berhenti di tanda baca, tidak berhenti di tengah frasa.

    python rapikan_jeda.py          -> semua Tools/suara/S_vo_*.wav yang belum dirapikan
    python rapikan_jeda.py ukur     -> cuma menghitung, tidak mengubah berkas

Yang dipanjangkan dan dipendekkan hanya bagian yang diam, jadi suaranya sendiri tidak disentuh.
Rekaman orang sungguhan (Tools/rekaman/<id>.*) tidak lewat sini.
"""
import json
import os
import re
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np

from buat_bicara import ARGS, CROW, ENGLISH, HOME, OUT, PRE, bring_back, NOTE, load, save, spoken, wanted

STEP = 0.005
# Lama jeda yang wajar tiap tanda, dalam detik: paling pendek dan paling panjang.
REST = {",": (0.13, 0.30), ".": (0.30, 0.55), "...": (0.42, 0.95)}
# Jeda di tengah frasa. Sampai 0,10 detik itu cuma mulut yang menutup untuk huruf p, t, atau k.
STRAY, CLOSED = 0.10, 0.065
# Huruf e di ujung kata Inggris hampir selalu diam.
VOWEL = re.compile(r"(?!e\b)[aeiouy]+" if ENGLISH else r"[aiueo]+")


def quiet(sound, rate):
    """Bagian diam di tengah ucapan: (awal, akhir) dalam cuplikan."""
    hop = int(rate * STEP)
    long = len(sound) // hop
    loud = np.sqrt((sound[:long * hop].reshape(long, hop) ** 2).mean(1))
    loud = np.convolve(loud, np.ones(3) / 3, "same")
    low = loud < 0.055 * np.percentile(loud, 97)
    on = np.nonzero(~low)[0]
    found, start = [], None
    for i in range(on[0], on[-1] + 1):
        if low[i] and start is None:
            start = i
        elif not low[i] and start is not None:
            found.append((start * hop, i * hop))
            start = None
    return [(a, b) for a, b in found if b - a >= 0.04 * rate], on[0] * hop, (on[-1] + 1) * hop


def marks(said):
    """Tanda baca di tengah kalimat: jenisnya dan letaknya sebagai bagian dari seluruh suku katanya."""
    text = spoken(said)
    whole = max(1, len(VOWEL.findall(text.lower())))
    found = []
    for m in re.finditer(r"\.\.\.|[.!?]+|[,;:]", text):
        at = len(VOWEL.findall(text[:m.start()].lower()))
        if 0 < at < whole:
            kind = "..." if m.group().startswith("...") else "," if m.group() in ",;:" else "."
            found.append((kind, at / whole))
    return found, whole


def match(sound, rate, said):
    """Tiap tanda baca dipasangkan dengan satu diam, berurutan. Yang dicari: letaknya dekat dan diamnya panjang."""
    rests, first, last = quiet(sound, rate)
    signs, whole = marks(said)
    talk = max(1, (last - first) - sum(b - a for a, b in rests))
    where, gone = [], 0
    for a, b in rests:
        where.append((a - first - gone) / talk)
        gone += b - a
    # Kira-kira satu setengah suku kata boleh meleset, lebih di kalimat panjang.
    free = max(1.6 / whole, 0.09)
    n, k = len(signs), len(rests)
    best = np.full((n + 1, k + 1), -1e9)
    best[0] = 0
    back = {}
    for i in range(1, n + 1):
        for j in range(k + 1):
            choice = [(best[i - 1, j] - 0.6, None)]
            if j:
                choice.append((best[i, j - 1], "lewat"))
                a, b = rests[j - 1]
                far = abs(where[j - 1] - signs[i - 1][1]) / free
                if far < 1.6:
                    choice.append((best[i - 1, j - 1] + min(1.0, (b - a) / rate / 0.2) - 0.5 * far, "pasang"))
            best[i, j], back[i, j] = max(choice, key=lambda one: one[0])
    pairs, i, j = {}, n, k
    while i:
        how = back[i, j]
        if how == "pasang":
            pairs[j - 1] = i - 1
            i, j = i - 1, j - 1
        elif how == "lewat":
            j -= 1
        else:
            i -= 1
    return rests, signs, pairs


def rhythm(sound, rate, said):
    """Ukurannya: tanda baca yang tidak diberi jeda, jeda di tengah frasa, dan jumlah tandanya."""
    rests, signs, pairs = match(sound, rate, said)
    stray = [(b - a) / rate for i, (a, b) in enumerate(rests) if i not in pairs and (b - a) / rate > STRAY]
    kept = [(signs[s][0], (rests[i][1] - rests[i][0]) / rate) for i, s in pairs.items()]
    return dict(tanda=len(signs), lepas=len(signs) - len(pairs), potong=stray, jeda=kept)


def even(sound, rate, said):
    rests, signs, pairs = match(sound, rate, said)
    out, at, fade = [], 0, int(0.004 * rate)
    for i, (a, b) in enumerate(rests):
        now = (b - a) / rate
        if i in pairs:
            least, most = REST[signs[pairs[i]][0]]
            # Yang sudah wajar dibiarkan. Yang terlalu pendek ditambah sampai agak di atas batas bawahnya, supaya jedanya tidak seragam.
            want = now if least <= now <= most else least + 0.25 * now if now < least else most
        else:
            want = CLOSED + 0.15 * (now - STRAY) if now > STRAY else now
        change = int((want - now) * rate)
        if abs(change) < 0.012 * rate:
            continue
        middle = (a + b) // 2
        if change < 0:
            left, right = middle + change // 2, middle + change // 2 - change
            piece = sound[at:left].copy()
            mix = np.linspace(0, 1, fade)
            head = sound[left:left + fade] * (1 - mix) + sound[right - fade:right] * mix
            out += [piece, head]
            at = right
        else:
            # Diamnya diulang bolak-balik, bukan diisi nol, supaya desah ruangannya tidak putus.
            room = sound[a + fade:b - fade] if b - a > 4 * fade else sound[a:b]
            loop = np.concatenate([room[::-1], room])
            fill = np.tile(loop, change // len(loop) + 1)[:change] * 0.7
            ramp = min(fade, change // 2)
            fill[:ramp] *= np.linspace(0, 1, ramp)
            fill[-ramp:] *= np.linspace(1, 0, ramp)
            out += [sound[at:middle], fill]
            at = middle
    return np.concatenate(out + [sound[at:]])


def one(job):
    name, said, write = job
    path = os.path.join(OUT, f"{PRE}{name}.wav")
    sound, rate = load(path)
    before = rhythm(sound, rate, said)
    new = even(sound, rate, said)
    if write and len(new) != len(sound):
        save(path, new, rate)
    return name, before, rhythm(new, rate, said), (len(new) - len(sound)) / rate


def main(write):
    todo, _ = wanted()
    note = bring_back()
    jobs = [(name, said, write) for name, (who, _, said, _) in todo.items() if not re.match(CROW, said) and not note.get(name, {}).get("jeda") and os.path.exists(os.path.join(OUT, f"{PRE}{name}.wav"))]
    with ProcessPoolExecutor(max(1, min(6, (os.cpu_count() or 2) - 2))) as pool:
        done = list(pool.map(one, jobs, chunksize=20))
    if write:
        for name, *_ in done:
            note.setdefault(name, {})["jeda"] = True
        json.dump(note, open(NOTE, "w", encoding="utf-8"))
    for who in sorted({todo[name][0] for name, *_ in done}):
        mine = [d for d in done if todo[d[0]][0] == who]
        for title, k in (("sebelum", 1), ("sesudah", 2)):
            signs = sum(d[k]["tanda"] for d in mine)
            kept = [t for d in mine for _, t in d[k]["jeda"]]
            print(f"{who:9} {title}: {len(mine)} kalimat, {signs} tanda baca, {sum(d[k]['lepas'] for d in mine)} tanpa jeda, jeda tengah {np.median(kept) if kept else 0:.2f} dtk, "
                  f"terpotong di tengah frasa {sum(len(d[k]['potong']) for d in mine)} kali", flush=True)


if __name__ == "__main__":
    main("ukur" not in ARGS)
