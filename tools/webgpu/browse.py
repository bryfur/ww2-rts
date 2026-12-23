#!/usr/bin/env python3
"""Play the browser build without a screen:  uv run --with playwright tools/webgpu/browse.py [--args "..."] [--software] [--script FILE] [--out DIR]
Starts tools/webgpu/serve.py and a Chromium with a profile of its own, waits for the game, then follows a script, a step a line:
  wait SECONDS | shot NAME | move X Y | click X Y [left|right|middle] | wheel X Y NOTCHES | drag X Y X2 Y2 [button] | key NAME | hold KEY SECONDS | size W H | war SECONDS (and Space whenever a paper has stopped the clock) | hear SECONDS NAME (NAME.wav: what the page plays; tools/webgpu/hear.py) | canvas | memory | spent | reload
Prints what the game says. Ends with 1 if the game stops, does not start, or WebGPU complains."""
import argparse, base64, glob, os, pathlib, subprocess, sys, tempfile, time, urllib.parse, wave
from playwright.sync_api import sync_playwright

here = pathlib.Path(__file__).resolve().parent
a = argparse.ArgumentParser()
a.add_argument("--args", default="")
a.add_argument("--script")
a.add_argument("--density", type=float, default=1, help="real pixels to one of the page's")
a.add_argument("--software", action="store_true", help="draw on the processor (SwiftShader)")
a.add_argument("--size", default="1280x720")
a.add_argument("--out", type=pathlib.Path, default=pathlib.Path("shots/web"))
a.add_argument("--port", type=int, default=8900)
a.add_argument("--map", default=os.environ.get("WW2_DATA", str(pathlib.Path.home() / "ww2-data")))
a.add_argument("--quiet-first", action="store_true", help="no sound before a click or a key, as in a browser as delivered")
a.add_argument("--nvidia", action="store_true", help="what an NVIDIA card on Linux needs without a screen")
a.add_argument("--line", type=float, default=0, help="as if over the internet: megabits a second")
a.add_argument("--url", help="a server that runs already, instead of one of our own: https://... If it asks for a name and a password: WW2_WEB_USER and WW2_WEB_PASSWORD in the environment")
a.add_argument("--patience", type=float, default=180)
a = a.parse_args()
a.out.mkdir(parents=True, exist_ok=True)
w, h = map(int, a.size.split("x"))
browser = os.environ.get("CHROMIUM") or sorted(glob.glob(str(pathlib.Path.home() / ".cache/ms-playwright/chromium-*/chrome-linux64/chrome")))[-1]
login = {"username": os.environ["WW2_WEB_USER"], "password": os.environ.get("WW2_WEB_PASSWORD", "")} if os.environ.get("WW2_WEB_USER") else None
flags = ["--enable-unsafe-webgpu", "--mute-audio"] + ([] if a.quiet_first else ["--autoplay-policy=no-user-gesture-required"])
flags += ["--use-webgpu-adapter=swiftshader"] if a.software else ["--use-angle=vulkan", "--ignore-gpu-blocklist"] + ([] if a.nvidia else ["--enable-features=Vulkan"])
import signal; signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))         # so that the browser and the server end with us
server = None if a.url else subprocess.Popen([sys.executable, here / "serve.py", "--port", str(a.port), "--map", a.map, "--line", str(a.line), *(["--models", os.environ["WW2_MODELS"]] if "WW2_MODELS" in os.environ else [])], stdout=subprocess.DEVNULL)
bad, said = [], []
t0 = time.time()
def hear(m):
    t = m.text
    said.append(t)
    if "validation:" in t or t.startswith("ww2: ") or "is lost" in t or "Uncaught" in t: bad.append(t)
    if len(said) < 4000: print(f"{time.time() - t0:6.1f}  {t[:400]}", flush=True)
def kinds(pid):
    """A process's resident memory by the names its mappings carry, MB; shared files with /dev/shm or memfd are the game's heap and what goes to the graphics card."""
    by, name = {}, ""
    for l in open(f"/proc/{pid}/smaps"):
        w = l.split()
        if "-" in w[0] and not w[0].endswith(":"): name = " ".join(w[5:]) or "[no name]"; name = "/dev/shm or memfd" if "memfd" in name or "/dev/shm" in name else "libraries" if name.startswith("/") else name
        elif w[0] == "Rss:": by[name] = by.get(name, 0) + int(w[1]) / 1024
    return ", ".join(f"{k} {v:.0f}" for k, v in sorted(by.items(), key=lambda e: -e[1]) if v >= 10)
def memory(cdp):
    """What the browser's processes hold, MB: resident, and what is theirs alone."""
    out = {}
    for p in cdp.send("SystemInfo.getProcessInfo")["processInfo"]:
        try: s = dict(l.split(":") for l in open(f"/proc/{p['id']}/smaps_rollup").read().splitlines()[1:])
        except OSError: continue
        if p["type"] == "renderer" and int(s["Rss"].split()[0]) > 500000: print("        the page by kind, MB:", kinds(p["id"]))
        k = out.setdefault(p["type"], [0, 0]); k[0] += int(s["Rss"].split()[0]) // 1024; k[1] += int(s["Pss"].split()[0]) // 1024
    return ", ".join(f"{k} {v[0]} resident ({v[1]} its share)" for k, v in out.items())
try:
    with sync_playwright() as p, tempfile.TemporaryDirectory() as home:
        c = p.chromium.launch_persistent_context(home, executable_path=browser, headless=True, args=flags, viewport={"width": w, "height": h}, device_scale_factor=a.density, http_credentials=login)
        cdp = c.browser.new_browser_cdp_session() if c.browser else None
        page = c.pages[0]
        page.add_init_script(path=str(here / "hear.js"))
        page.on("console", hear)
        page.on("response", lambda r: r.status >= 400 and print(f"{r.status} {r.url}"))
        page.on("pageerror", lambda e: hear(type("M", (), {"text": "Uncaught " + str(e)})))
        page.on("crash", lambda *_: bad.append("the page crashed"))
        url = (a.url or f"http://127.0.0.1:{a.port}/") + ("?" + urllib.parse.quote(a.args) if a.args else "")
        def start():
            said.clear()
            page.goto(url)
            until = time.time() + a.patience
            while not any(s.startswith("shown") for s in said) and not bad and time.time() < until: page.wait_for_timeout(200)
            if not any(s.startswith("shown") for s in said): bad.append("the game did not start: " + page.inner_text("#word"))
        for _ in range(0 if a.url else 50):
            try: page.request.get(f"http://127.0.0.1:{a.port}/index.html"); break
            except Exception: time.sleep(0.1)
        start()
        steps = pathlib.Path(a.script).read_text().splitlines() if a.script else ["wait 5", "shot first"]
        for line in steps:
            s = line.split("#")[0].split()
            if not s or bad: continue
            n = [float(x) if x.replace(".", "", 1).lstrip("-").isdigit() else x for x in s[1:]]
            if s[0] == "wait": page.wait_for_timeout(n[0] * 1000)
            elif s[0] == "war":
                until, seen = time.time() + n[0], len(said)
                while time.time() < until and not bad:
                    page.wait_for_timeout(200)
                    if any(t.split(" ", 1)[-1].startswith("war held") for t in said[seen:]): page.wait_for_timeout(500); page.keyboard.press("Space")
                    seen = len(said)
            elif s[0] == "shot": page.screenshot(path=str(a.out / (s[1] + ".png"))); print(f"{time.time() - t0:6.1f}  picture {a.out / (s[1] + '.png')}")
            elif s[0] == "move": page.mouse.move(n[0], n[1])
            elif s[0] == "click": page.mouse.click(n[0], n[1], button=s[3] if len(s) > 3 else "left")
            elif s[0] == "wheel":
                page.mouse.move(n[0], n[1])
                for _ in range(int(abs(n[2]))): page.mouse.wheel(0, -100 if n[2] > 0 else 100); page.wait_for_timeout(35)
            elif s[0] == "drag":
                page.mouse.move(n[0], n[1]); page.mouse.down(button=s[5] if len(s) > 5 else "left")
                page.mouse.move(n[2], n[3], steps=12); page.mouse.up(button=s[5] if len(s) > 5 else "left")
            elif s[0] == "key": page.keyboard.press(s[1])
            elif s[0] == "hold": page.keyboard.down(s[1]); page.wait_for_timeout(n[1] * 1000); page.keyboard.up(s[1])
            elif s[0] == "memory":
                print(f"{time.time() - t0:6.1f}  memory, MB: {memory(cdp) if cdp else '?'}; game's heap {page.evaluate('Module.HEAPU8 ? Module.HEAPU8.length / 1048576 : wasmMemory.buffer.byteLength / 1048576'):.0f}")

            elif s[0] == "size": page.set_viewport_size({"width": int(n[0]), "height": int(n[1])})
            elif s[0] == "hear":
                print(f"{time.time() - t0:6.1f}  sound: {page.evaluate('ww2Ear.state()')}")
                page.evaluate("ww2Ear.on = true"); page.wait_for_timeout(n[0] * 1000); page.evaluate("ww2Ear.on = false")
                rate = page.evaluate("ww2Ear.context ? ww2Ear.context.sampleRate : 48000")
                with wave.open(str(a.out / (s[2] + ".wav")), "wb") as w: w.setparams((2, 2, int(rate), 0, "NONE", "")); w.writeframes(base64.b64decode(page.evaluate("ww2Tape()")))
            elif s[0] == "canvas": print(f"{time.time() - t0:6.1f}  canvas {page.evaluate('(() => { const r = canvas.getBoundingClientRect(); return [canvas.width, canvas.height, r.width, r.height, devicePixelRatio, !!document.fullscreenElement].join(\' \') })()')}")
            elif s[0] == "spent":
                got = page.request.get(f"http://127.0.0.1:{a.port}/spent").json()
                print(f"{time.time() - t0:6.1f}  over the line, MB: {sum(got.values()) / 1e6:.1f}: " + ", ".join(f"{k} {v / 1e6:.1f}" for k, v in sorted(got.items(), key=lambda e: -e[1])))
            elif s[0] == "reload": start()
        page.screenshot(path=str(a.out / "last.png"))
        c.close()
finally:
    if server: server.terminate()
for b in bad[:5]: print("BAD:", b[:600])
sys.exit(bool(bad))
