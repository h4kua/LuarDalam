"""Menyatukan gambar dari rekam.sh menjadi MP4 selagi gamenya berjalan, dan menghapus tiap gambar yang sudah masuk supaya disk tidak penuh."""
import os, subprocess, sys, time

folder, out, seconds = sys.argv[1], sys.argv[2], float(sys.argv[3])
RATE = int(sys.argv[4]) if len(sys.argv) > 4 else 30
total, quiet = int(seconds * RATE), 0
ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-framerate", str(RATE), "-c:v", "bmp", "-i", "-",
                       "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-pix_fmt", "yuv420p", out], stdin=subprocess.PIPE)
n, alone = 0, 0
# Memuat gamenya bisa lama. Setelah gambar pertama, diam 40 detik berarti permainannya sudah selesai.
while n < total and quiet < (40 if n else 900):
    path, after = f"{folder}/f{n:05d}.bmp", f"{folder}/f{n + 1:05d}.bmp"
    # Gambar berikutnya sudah ada, berarti yang ini selesai ditulis. Gambar terakhir tidak punya penerus, jadi ditunggu 5 detik sejak ia muncul.
    there = os.path.exists(path)
    alone = alone + 0.05 if there else 0
    if there and (os.path.exists(after) or alone > 5):
        try:
            with open(path, "rb") as f:
                data = f.read()
            os.remove(path)
        except PermissionError:
            # Masih dipegang gamenya.
            time.sleep(0.05)
            quiet += 0.05
            continue
        ff.stdin.write(data)
        n, quiet, alone = n + 1, 0, 0
    else:
        time.sleep(0.05)
        quiet += 0.05
ff.stdin.close()
ff.wait()
print(f"{n} gambar, {n / RATE:.1f} detik")
