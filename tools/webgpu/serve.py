#!/usr/bin/env python3
"""A server for testing the game in a browser on this machine: tools/webgpu/serve.py [--port 8900] [--map DIR] [--line MBITS]
Serves out/web/ with the two headers threads need, data/, and the map's folder as map/, by ranges. Listens on 127.0.0.1 only.
--line: as if over the internet, so many megabits a second for all requests together and 30 ms to the server; /spent tells what has gone over it."""
import argparse, collections, gzip, http.server, json, os, pathlib, re, threading, time, urllib.parse

root = pathlib.Path(__file__).resolve().parents[2]
a = argparse.ArgumentParser()
a.add_argument("--port", type=int, default=8900)
a.add_argument("--map", type=pathlib.Path, default=pathlib.Path(os.environ.get("WW2_DATA", pathlib.Path.home() / "ww2-data")))
a.add_argument("--models", type=pathlib.Path, help="another file of models than the map folder's models.pack")
a.add_argument("--kept", action="store_true", help="serve the copy that tools/webgpu/keep made")
a.add_argument("--line", type=float, default=0, help="megabits a second")
a = a.parse_args()
page = root / ("out/play" if a.kept else "out/web")
if a.kept: root = page
PIECES = {"europe.map", "south.map", "europe8.map", "europe.net", "world.globe", "models.pack", "europe.sky.parts", "asia.map", "asia.net", "asia.sky.parts"}            # read by ranges; the other files of the map go to the browser whole
WHOLE = {"europe.squares", "europe.same", "europe.areas", "europe.sea", "europe.depth", "names-1936.tsv", "europe.vec", "europe.sky", "europe.land", "font.bin", "forts.tsv", "rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin", "rail-africa.lin", "rail-missing.lin", "rail-tunnels.lin"}

lock, free, spent, packed = threading.Lock(), 0.0, collections.Counter(), {}
def pack(f):
    """The file as a real server would send it, if that is less."""
    k = (str(f), f.stat().st_mtime)
    if k not in packed: b = f.read_bytes(); z = gzip.compress(b, 6); packed[k] = z if len(z) < len(b) * 0.95 else None
    return packed[k]

# The map's folder may hold less/, made by tools/webgpu/less: the same tables in fewer bytes. What is there goes in place of the great ones,
# unless the map is newer.
ASIDE = {"asia.squares", "asia.areas", "asia.vec", "asia-odbl.vec", "asia-bysa.vec", "asia-gaps.lin", "asia-tunnels.lin", "asia.wet", "asia.land", "asia.depth", "asia.sky", "asia.map.index.less", "asia.net.index.less"}      # not with the page: when somebody looks at Asia
LESS = {"europe.vec.less": "europe.vec", "europe.sky.parts": "europe.sky", "europe.map.index.less": "europe.map", "south.map.index.less": "south.map", "europe.net.index.less": "europe.net", "asia.sky.parts": "asia.sky", "asia.map.index.less": "asia.map", "asia.net.index.less": "asia.net"}
def on_map(name):
    if name not in LESS: return a.map / name
    f, of = a.map / "less" / name, a.map / LESS[name]
    return f if f.is_file() and of.is_file() and f.stat().st_mtime >= of.stat().st_mtime else a.map / "none"
def whole():
    less = {n for n in LESS if on_map(n).is_file()}
    return {n for n in WHOLE if n not in {LESS[k] for k in less}} | less - PIECES - ASIDE

class Handler(http.server.SimpleHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    extensions_map = http.server.SimpleHTTPRequestHandler.extensions_map | {".wasm": "application/wasm", ".js": "text/javascript"}

    def find(self):
        parts = [p for p in urllib.parse.unquote(urllib.parse.urlsplit(self.path).path).split("/") if p]
        if any(p in ("..", ".") for p in parts): return None
        if parts == ["map", "models.pack"] and a.models: return a.models
        if parts[:2] == ["map", "music"] and len(parts) == 3: return next((f for d in ("out/assets/music", "assets/music") if (f := root / d / parts[2]).is_file()), None)
        if parts[:1] == ["map"]: return on_map(parts[1]) if len(parts) == 2 and parts[1] in PIECES | WHOLE | ASIDE | set(LESS) else None
        if parts[:1] == ["data"]: return root.joinpath(*parts)
        return page.joinpath(*(parts or ["index.html"]))

    def send(self, code, kind, size, **more):
        self.send_response(code)
        for k, v in {"Content-Type": kind, "Content-Length": size, "Cross-Origin-Opener-Policy": "same-origin", "Cross-Origin-Embedder-Policy": "require-corp",
                     "Cross-Origin-Resource-Policy": "same-origin", "Accept-Ranges": "bytes", "Cache-Control": "no-cache"}.items(): self.send_header(k, str(v))
        for k, v in more.items(): self.send_header(k.replace("_", "-"), v)
        self.end_headers()

    def body(self, name, chunks):
        """Send it, no faster than the line."""
        global free
        for b in chunks:
            if a.line:
                with lock: free = max(free, time.monotonic()) + len(b) * 8 / a.line / 1e6; until = free
                time.sleep(max(0, until - time.monotonic()))
            with lock: spent[name] += len(b)
            self.wfile.write(b)

    def do_GET(self):
        if self.path == "/spent":
            b = json.dumps(spent).encode()
            self.send(200, "application/json", len(b)); self.wfile.write(b)
            return
        if a.line: time.sleep(0.03)
        if self.path == "/files.json":
            some = [{"path": f.relative_to(root).as_posix(), "size": f.stat().st_size} for f in sorted((root / "data").rglob("*")) if f.is_file() and f.suffix != ".jpg"]       # those come when they are wanted: src/render/photos.cpp
            some += [{"path": "map/" + n, "size": on_map(n).stat().st_size} for n in sorted(whole()) if on_map(n).is_file()]
            b = json.dumps(some).encode()
            self.send(200, "application/json", len(b)); self.body("files.json", [b])
            return
        f = self.find()
        if not f or not f.is_file(): self.send(404, "text/plain", 0); return
        size, kind = f.stat().st_size, self.guess_type(str(f))
        name = f.name if f.name in PIECES | WHOLE | ASIDE | set(LESS) or f.parent == page else "data"
        pieces = lambda o, n: iter(lambda: o.read(min(1 << 16, n - o.tell())), b"")
        with open(f, "rb") as o:
            m = re.fullmatch(r"bytes=(\d+)-(\d*)", self.headers.get("Range", ""))
            if not m:
                z = pack(f) if "gzip" in self.headers.get("Accept-Encoding", "") else None
                if z: self.send(200, kind, len(z), Content_Encoding="gzip"); self.body(name, (z[i:i + 65536] for i in range(0, len(z), 65536)))
                else: self.send(200, kind, size); self.body(name, pieces(o, size))
                return
            lo = int(m[1]); hi = min(int(m[2] or size - 1), size - 1)
            if lo > hi: self.send(416, kind, 0, Content_Range=f"bytes */{size}"); return
            self.send(206, kind, hi - lo + 1, Content_Range=f"bytes {lo}-{hi}/{size}")
            o.seek(lo); self.body(name, pieces(o, hi + 1))

    def log_message(self, *_): pass

class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True
    def handle_error(self, *_): pass                        # a browser that hangs up

print(f"http://127.0.0.1:{a.port}/   map from {a.map}")
Server(("127.0.0.1", a.port), Handler).serve_forever()
