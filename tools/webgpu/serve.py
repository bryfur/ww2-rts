#!/usr/bin/env python3
"""A server for testing the game in a browser on this machine: tools/webgpu/serve.py [--port 8900] [--map DIR]
Serves out/web/ with the two headers threads need, data/, and the map's folder as map/, by ranges. Listens on 127.0.0.1 only."""
import argparse, http.server, json, os, pathlib, re, shutil, urllib.parse

root = pathlib.Path(__file__).resolve().parents[2]
a = argparse.ArgumentParser()
a.add_argument("--port", type=int, default=8900)
a.add_argument("--map", type=pathlib.Path, default=pathlib.Path(os.environ.get("WW2_DATA", pathlib.Path.home() / "ww2-data")))
a.add_argument("--models", type=pathlib.Path, help="another file of models than the map folder's models.pack")
a.add_argument("--kept", action="store_true", help="serve the copy that tools/webgpu/keep made")
a = a.parse_args()
page = root / ("out/play" if a.kept else "out/web")
if a.kept: root = page
PIECES = {"europe.map", "europe8.map", "europe.net", "models.pack"}            # read by ranges; the other files of the map go to the browser whole
WHOLE = {"europe.vec", "europe.sky", "europe.land", "font.bin", "forts.tsv", "rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin"}

class Handler(http.server.SimpleHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    extensions_map = http.server.SimpleHTTPRequestHandler.extensions_map | {".wasm": "application/wasm", ".js": "text/javascript"}

    def find(self):
        parts = [p for p in urllib.parse.unquote(urllib.parse.urlsplit(self.path).path).split("/") if p]
        if any(p in ("..", ".") for p in parts): return None
        if parts == ["map", "models.pack"] and a.models: return a.models
        if parts[:1] == ["map"]: return a.map / parts[1] if len(parts) == 2 and parts[1] in PIECES | WHOLE else None
        if parts[:1] == ["data"]: return root.joinpath(*parts)
        return page.joinpath(*(parts or ["index.html"]))

    def send(self, code, kind, size, **more):
        self.send_response(code)
        for k, v in {"Content-Type": kind, "Content-Length": size, "Cross-Origin-Opener-Policy": "same-origin", "Cross-Origin-Embedder-Policy": "require-corp",
                     "Cross-Origin-Resource-Policy": "same-origin", "Accept-Ranges": "bytes", "Cache-Control": "no-cache"}.items(): self.send_header(k, str(v))
        for k, v in more.items(): self.send_header(k.replace("_", "-"), v)
        self.end_headers()

    def do_GET(self):
        if self.path == "/files.json":
            some = [{"path": f.relative_to(root).as_posix(), "size": f.stat().st_size} for f in sorted((root / "data").rglob("*")) if f.is_file()]
            some += [{"path": "map/" + n, "size": (a.map / n).stat().st_size} for n in sorted(WHOLE) if (a.map / n).is_file()]
            b = json.dumps(some).encode()
            self.send(200, "application/json", len(b)); self.wfile.write(b)
            return
        f = self.find()
        if not f or not f.is_file(): self.send(404, "text/plain", 0); return
        size, kind = f.stat().st_size, self.guess_type(str(f))
        with open(f, "rb") as o:
            m = re.fullmatch(r"bytes=(\d+)-(\d*)", self.headers.get("Range", ""))
            if not m: self.send(200, kind, size); shutil.copyfileobj(o, self.wfile, 1 << 20); return
            lo = int(m[1]); hi = min(int(m[2] or size - 1), size - 1)
            if lo > hi: self.send(416, kind, 0, Content_Range=f"bytes */{size}"); return
            self.send(206, kind, hi - lo + 1, Content_Range=f"bytes {lo}-{hi}/{size}")
            o.seek(lo); self.wfile.write(o.read(hi - lo + 1))

    def log_message(self, *_): pass

class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True
    def handle_error(self, *_): pass                        # a browser that hangs up

print(f"http://127.0.0.1:{a.port}/   map from {a.map}")
Server(("127.0.0.1", a.port), Handler).serve_forever()
