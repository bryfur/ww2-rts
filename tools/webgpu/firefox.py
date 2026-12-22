#!/usr/bin/env python3
"""Does the browser build run in Firefox?  tools/webgpu/firefox.py [--seconds 40] [--args "..."] [--pref name=value]...
A headless Firefox with a profile of its own, driven by Marionette. Prints what the page says and leaves a picture."""
import argparse, base64, json, os, pathlib, socket, subprocess, sys, tempfile, time, urllib.parse
here = pathlib.Path(__file__).resolve().parent
a = argparse.ArgumentParser()
a.add_argument("--seconds", type=float, default=40)
a.add_argument("--args", default="")
a.add_argument("--pref", action="append", default=[])
a.add_argument("--out", default="shots/web/firefox.png")
a.add_argument("--port", type=int, default=8901)
a = a.parse_args()
import signal; signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))         # so that the browser and the server end with us
with tempfile.TemporaryDirectory(dir=os.environ.get("TMP_FIREFOX", str(pathlib.Path.home()))) as home:
    prefs = {"marionette.port": 2829, "browser.shell.checkDefaultBrowser": False, "datareporting.policy.dataSubmissionEnabled": False, "app.update.enabled": False} | dict(p.split("=", 1) for p in a.pref)
    say = lambda v: v if v in ("true", "false") else json.dumps(v) if not str(v).lstrip("-").isdigit() or isinstance(v, int) else v
    (pathlib.Path(home) / "user.js").write_text("".join(f"user_pref({json.dumps(k)}, {say(v)});\n" for k, v in prefs.items()))
    server = subprocess.Popen([sys.executable, here / "serve.py", "--port", str(a.port)], stdout=subprocess.DEVNULL)
    fox = subprocess.Popen(["firefox", "--headless", "--no-remote", "--profile", home, "--marionette", "--width", "1280", "--height", "720"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        for _ in range(100):
            try: s = socket.create_connection(("127.0.0.1", 2829), 1); break
            except OSError: time.sleep(0.3)
        s.settimeout(60)
        f = s.makefile("rb")
        def hear():
            n = b""
            while (c := f.read(1)) != b":": n += c
            return json.loads(f.read(int(n)))
        hear(); k = 0
        def do(name, **args):
            global k
            k += 1
            m = json.dumps([0, k, name, args]).encode()
            s.sendall(str(len(m)).encode() + b":" + m)
            r = hear()
            if r[2]: raise SystemExit(f"{name}: {r[2].get('message')}")
            return r[3]
        do("WebDriver:NewSession")
        do("WebDriver:Navigate", url=f"http://127.0.0.1:{a.port}/?" + urllib.parse.quote(a.args))
        script = "return [window.ww2Said || [], document.getElementById('word').textContent, !!navigator.gpu, navigator.userAgent]"
        seen, t0 = 0, time.time()
        while time.time() < t0 + a.seconds:
            said, word, gpu, agent = do("WebDriver:ExecuteScript", script=script, args=[])["value"]
            for l in said[seen:]: print(f"{time.time() - t0:6.1f}  {l[:300]}", flush=True)
            seen = len(said)
            time.sleep(1)
        print(agent, "| navigator.gpu:", gpu, "| curtain:", word)
        pathlib.Path(a.out).write_bytes(base64.b64decode(do("WebDriver:TakeScreenshot", full=False)["value"]))
    finally:
        fox.terminate(); server.terminate(); fox.wait(20)
