#!/bin/bash
# Membuka Unreal Editor tanpa jendela untuk proyek ini, dengan server MCP di port 8010.
# Port 8000 dibiarkan untuk editor yang dibuka sendiri dari Epic Games Launcher.
P="$(cygpath -m "$(cd "$(dirname "$0")/../.." && pwd)")"
export MSYS_NO_PATHCONV=1
exec "${UE:-/e/UE_5.9}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/RumahDiTangan.uproject" -AgentMode -RenderOffscreen -nosound -NoLoadStartupPackages \
  -ModelContextProtocolStartServer -ModelContextProtocolPort=8010 -HangTimeout=0 "-abslog=$P/Saved/Logs/EditorMcp.log" > /dev/null 2>&1
