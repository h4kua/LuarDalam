"""Merangkum catatan CSV mesin: biaya GPU per tahap (median 300 bingkai terakhir).

Buat catatannya dengan:
  PERINTAH="r.GPUCsvStatsEnabled 1, csvprofile frames=1100" GAMBAR=1 BATAS=62 bash uji.sh hanyut
"""
import csv
import glob
import os
import statistics

HERE = os.path.dirname(os.path.abspath(__file__))
files = sorted(glob.glob(os.path.join(HERE, "../Saved/Profiling/**/*.csv"), recursive=True), key=os.path.getmtime)
if not files:
    raise SystemExit("tidak ada catatan CSV")
rows = list(csv.reader(open(files[-1], encoding="utf-8", errors="ignore")))
head = rows[0]
body = [r for r in rows[1:] if len(r) >= len(head) - 1 and r[0] != head[0]][-300:]
found = []
for i, name in enumerate(head):
    if name.startswith("GPU") or name in ("FrameTime", "GameThreadTime", "RenderThreadTime", "RHIThreadTime"):
        try:
            found.append((statistics.median(float(r[i] or 0) for r in body), name))
        except (ValueError, IndexError):
            pass
print(os.path.basename(files[-1]), len(body), "bingkai")
for value, name in sorted(found, reverse=True)[:30]:
    print(f"{value:7.2f} ms  {name}")
