"""Klien kecil untuk server MCP di Unreal Editor (plugin ModelContextProtocol).

  python ue.py daftar                              -> semua toolset
  python ue.py jelaskan <toolset>                  -> isi satu toolset
  python ue.py panggil <toolset> <alat> '<json>'   -> menjalankan alat (atau @berkas.json)
"""
import json
import os
import sys
import urllib.request

URL = os.environ.get("UE_MCP", "http://127.0.0.1:8000/mcp")


class Unreal:
    def __init__(self, timeout=300):
        self.session, self.count, self.timeout = None, 0, timeout
        self.info = self.send("initialize", {"protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "rdt", "version": "1"}})
        self.send("notifications/initialized", None, notify=True)

    def send(self, method, params, notify=False):
        body = {"jsonrpc": "2.0", "method": method}
        if params is not None:
            body["params"] = params
        if not notify:
            self.count += 1
            body["id"] = self.count
        headers = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream", "MCP-Protocol-Version": "2025-06-18"}
        if self.session:
            headers["Mcp-Session-Id"] = self.session
        request = urllib.request.Request(URL, json.dumps(body).encode(), headers)
        with urllib.request.urlopen(request, timeout=self.timeout) as reply:
            self.session = reply.headers.get("Mcp-Session-Id") or self.session
            if notify:
                return None
            if "event-stream" in (reply.headers.get("Content-Type") or ""):
                for line in reply:
                    if line.startswith(b"data:"):
                        data = json.loads(line[5:])
                        if data.get("id") == self.count:
                            break
            else:
                data = json.loads(reply.read())
        if "error" in data:
            raise RuntimeError(json.dumps(data["error"], ensure_ascii=False))
        return data["result"]

    def tool(self, name, arguments=None):
        return self.send("tools/call", {"name": name, "arguments": arguments or {}})

    def call(self, toolset, tool, arguments=None):
        return self.tool("call_tool", {"toolset_name": toolset, "tool_name": tool, "arguments": arguments or {}})


def show(result):
    for part in result.get("content", []):
        if part.get("type") == "text":
            print(part["text"])
        elif part.get("type") == "image":
            import base64
            path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "gambar.png")
            with open(path, "wb") as f:
                f.write(base64.b64decode(part["data"]))
            print("GAMBAR", path)
    if result.get("isError"):
        print("GAGAL")


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    ue, args = Unreal(), sys.argv[1:]
    if args[0] == "daftar":
        print(json.dumps(ue.info.get("serverInfo")), [t["name"] for t in ue.send("tools/list", {})["tools"]])
        show(ue.tool("list_toolsets"))
    elif args[0] == "jelaskan":
        show(ue.tool("describe_toolset", {"toolset_name": args[1]}))
    else:
        raw = args[3] if len(args) > 3 else "{}"
        show(ue.call(args[1], args[2], json.load(open(raw[1:], encoding="utf-8")) if raw.startswith("@") else json.loads(raw)))
