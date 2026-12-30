#!/bin/bash
# Merekam satu bagian menjadi video dengan suaranya, tanpa tulisan di layar, dimainkan pemain otomatis.
#   bash rekam.sh bos 138            -> Saved/Film/bos.mp4 dan bos.wav, 138 detik
#   DARI=60 bash rekam.sh selesai 105   -> videonya mulai detik 60, suaranya tetap dari awal
#   LEBAR=1080 TINGGI=1920 bash rekam.sh adegan 70
# Ukuran bawaan 2160x960: belahan kiri dan kanan masing-masing 1080x960, jadi bisa ditumpuk menjadi video tegak 1080x1920.
cd "$(dirname "$0")"
P="${PROYEK:-$(cygpath -m "$(cd .. && pwd)")}"
K="$P/Saved/Film"; G="$K/$1${NAMA}_gambar"; mkdir -p "$G"; rm -f "$P/Saved/BouncedWavFiles/$1.wav"
export MSYS_NO_PATHCONV=1
"${UE:-/e/UE_5.9}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/RumahDiTangan.uproject" -game -RdtAuto=$1 -RdtRekam=$2 -RdtFilmDari=${DARI:-0} "-RdtFilm=$G" -usefixedtimestep -fps=30 -DeterministicAudio \
  -windowed -ResX=${LEBAR:-2160} -ResY=${TINGGI:-960} -ForceRes -RenderOffscreen -unattended -nosplash -abslog="$P/Saved/Logs/Rekam_$1${NAMA}.log" $LAIN "-ExecCmds=r.VSync 0, r.DynamicRes.OperationMode 0, r.ScreenPercentage 100" > /dev/null 2>&1 &
GAME=$!
python film.py "$G" "$K/$1${NAMA}.mp4" $(($2 - ${DARI:-0}))
# Rekaman panjang suaranya ratusan MB, jadi ditunggu sampai ukurannya tidak bertambah lagi.
W="$P/Saved/BouncedWavFiles/$1.wav"; B=0
for i in $(seq 1 120); do U=$(stat -c %s "$W" 2>/dev/null || echo 0); [ "$U" -gt 0 ] && [ "$U" = "$B" ] && break; B=$U; sleep 2; done
kill $GAME 2>/dev/null; wait; rm -rf "$G"
mv -f "$P/Saved/BouncedWavFiles/$1.wav" "$K/$1${NAMA}.wav"; ls -la "$K/$1${NAMA}".*
