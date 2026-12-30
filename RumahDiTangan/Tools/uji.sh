#!/bin/bash
# Menjalankan beberapa skenario sekaligus. Contoh:
#   bash uji.sh selesai hanyut tabrak        (tanpa gambar, cepat)
#   GAMBAR=1 bash uji.sh selesai             (dengan gambar 1920x1080 dan fps, tanpa membuka jendela)
#   SUARA="-DeterministicAudio -RdtRekam=55" bash uji.sh balon   (merekam suaranya ke Saved/BouncedWavFiles tanpa membunyikannya)
#   bash uji.sh unit                         (uji unit)
P="${PROYEK:-$(cygpath -m "$(cd "$(dirname "$0")/.." && pwd)")}"
X="${UE:-/e/UE_5.9}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
export MSYS_NO_PATHCONV=1
satu() {
  if [ "$1" = unit ]; then
    "$X" "$P/RumahDiTangan.uproject" -nullrhi -unattended -nosplash -nosound -stdout -abslog="$P/Saved/Logs/Uji_unit.log" "-ExecCmds=Automation RunTests ${UNIT:-Rdt.}; Quit" 2>&1 |
      grep -aoE "Test Completed.*|Fatal error.*" | sed -E 's/Test Completed. Result=\{([A-Za-z]+)\} Name=\{([^}]*)\}.*/UNIT \1 \2/'
    return
  fi
  if [ -n "$GAMBAR" ]; then M=(-windowed -ResX=${LEBAR:-1920} -ResY=${TINGGI:-1080} -ForceRes -RenderOffscreen "-ExecCmds=t.MaxFPS 0, r.VSync 0${PERINTAH:+, $PERINTAH}"); elif [ -n "$SUARA" ]; then M=(-nullrhi -usefixedtimestep -fps=60); else M=(-nullrhi -benchmark -fps=60); fi
  H=$(timeout ${BATAS:-280} "$X" "$P/RumahDiTangan.uproject" -game -RdtAuto=$1 $LAIN -unattended -nosplash ${SUARA:--nosound} -stdout -abslog="$P/Saved/Logs/Uji_$1.log" "${M[@]}" 2>&1 |
    grep -aoE "RDT_HASIL.*|RDT_TEMBUS.*|RDT_JATUH.*|Fatal error.*|Assertion failed.*|Ensure condition.*" | awk '/RDT_JATUH/ && ++n > 4 {next} 1')
  echo "${H:-RDT_HASIL|$1|GAGAL|tidak ada hasil}"
}
for s in "$@"; do satu $s & done; wait
