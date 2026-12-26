"""python py.py berkas.py  -> menjalankan skrip Python di Unreal Editor yang terbuka."""
import json, sys, ue
sys.stdout.reconfigure(encoding="utf-8")
code = open(sys.argv[1], encoding="utf-8").read() if sys.argv[1] != "-" else sys.stdin.read()
r = ue.Unreal(600).call("editor_toolset.toolsets.python_scripting.PythonScriptingTools", "execute_python", {"script": {"content": code, "language": "Python"}})
ue.show(r)
