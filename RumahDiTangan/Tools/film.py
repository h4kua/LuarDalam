"""Menyatukan gambar dari rekam.sh menjadi MP4 selagi gamenya berjalan, dan menghapus tiap gambar yang sudah masuk supaya disk tidak penuh."""
import os, subprocess, sys, time

folder, out, seconds = sys.argv[1], sys.argv[2], float(sys.argv[3])
total, quiet = int(seconds * 30), 0
ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-framerate", "30", "-c:v", "bmp", "-i", "-",
                       "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-pix_fmt", "yuv420p", out], stdin=subprocess.PIPE)
n = 0
while n < total and quiet < 120:
    path, after = f"{folder}/f{n:05d}.bmp", f"{folder}/f{n + 1:05d}.bmp"
    # Gambar berikutnya sudah ada, berarti yang ini selesai ditulis.
    if os.path.exists(path) and (os.path.exists(after) or quiet > 5):
        with open(path, "rb") as f:
            ff.stdin.write(f.read())
        os.remove(path)
        n, quiet = n + 1, 0
    else:
        time.sleep(0.05)
        quiet += 0.05
ff.stdin.close()
ff.wait()
print(f"{n} gambar, {n / 30:.1f} detik")
