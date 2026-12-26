"""Mengukur seberapa sering bunyi menumpuk, dari catatan RDT_BUNYI (jalankan permainannya dengan -LogCmds="LogRdt Verbose").

Satu catatan memuat permintaan aslinya dan hasil pengatur bunyi (RdtMixer), jadi sebelum dan sesudahnya dibandingkan pada permainan yang sama.
    python ukur_ramai.py ../Saved/Logs/Uji_selesai.log
"""
import sys

rows = []
for line in open(sys.argv[1], encoding="utf8", errors="ignore"):
    if "RDT_BUNYI|" in line:
        time, name, side, vol, gain, long, talk = line.split("RDT_BUNYI|")[1].strip().split("|")
        if not name.startswith(("ui_", "bunyi_", "suara_")):
            rows.append((float(time), name, float(vol), float(gain), min(float(long), 1.2), talk == "1"))


def crowd(events):
    """Detik dengan sekian bunyi sekaligus, dan pasangan yang mulai hampir bersamaan."""
    edges = sorted([(t, 1) for t, l in events] + [(t + l, -1) for t, l in events])
    now, last, spent = 0, 0.0, {}
    for t, step in edges:
        spent[now] = spent.get(now, 0.0) + t - last
        now, last = now + step, t
    starts = [t for t, _ in events]
    return sum(s for n, s in spent.items() if n >= 3), sum(s for n, s in spent.items() if n >= 5), max(spent, default=0), sum(b - a < 0.08 for a, b in zip(starts, starts[1:]))


span = rows[-1][0] - rows[0][0]
for title, floor in (("tanpa pengatur", None), ("dengan pengatur", 0.0)):
    kept = [r for r in rows if floor is None or r[3] > floor]
    loud = [r for r in kept if r[2] * (1.0 if floor is None else r[3]) > 0.12]
    three, five, top, pairs = crowd([(r[0], r[4]) for r in loud])
    talk = [r[2] * (1.0 if floor is None else r[3]) for r in kept if r[5]]
    print(f"{title}: {len(kept)} bunyi dalam {span:.0f} s, tiga atau lebih sekaligus {three:.1f} s, lima atau lebih {five:.1f} s, paling banyak {top}, "
          f"bertabrakan {pairs}, saat bicara {len(talk)} bunyi rata-rata {sum(talk) / max(len(talk), 1):.2f}")
