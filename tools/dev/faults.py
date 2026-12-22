#!/usr/bin/env python3
"""What the sanitizers and Vulkan's validation have said in the logs of tools/dev/asan: faults.py FOLDER... ; one line a fault, and the runs it was in."""
import collections, pathlib, re, sys

root = str(pathlib.Path(__file__).resolve().parents[2]) + "/"
found = collections.OrderedDict()
def add(run, where, what):
    found.setdefault((where, what), collections.Counter())[run] += 1
def ours(lines):
    """The first place of a stack that lies in our own code, and who called it."""
    at = []
    for l in lines:
        m = re.match(r"\s+#\d+ .*?((?:src|shaders)/[\w/.-]+):(\d+)", l)
        if m and "/_deps/" not in l and "libsanitizer" not in l: at.append(m[1] + ":" + m[2])
        if len(at) == 3: break
    return " < ".join(dict.fromkeys(at)) or "outside our code"
for folder in sys.argv[1:]:
    for log in sorted(pathlib.Path(folder).glob("*/log")):
        run, lines = log.parent.name, log.read_text(errors="replace").splitlines()
        for i, l in enumerate(lines):
            if m := re.search(r"(\S+?):(\d+):\d+: runtime error: (.*)", l):
                what = re.sub(r"0x[0-9a-fN]+", "0x..", re.sub(r"(?<![a-z_])-?\d+(\.\d+)?(e[+-]?\d+)?", "N", re.sub(r"0x[0-9a-f]+", "0xN", m[3])))
                stack = []
                for k in lines[i + 1:i + 40]:
                    if not re.match(r"\s+#", k): break
                    stack.append(k)
                here = re.sub(r"^.*?((?:src|shaders)/)", r"\1", m[1]) + ":" + m[2]
                add(run, ours(stack) if stack and "outside" not in ours(stack) else here, what)
            elif m := re.search(r"ERROR: (?:Address|UndefinedBehavior)Sanitizer:? (\S+)", l):
                why = next((k for k in lines[max(0, i - 6):i] if "Assertion" in k), "")
                add(run, ours(lines[i:i + 40]), m[1] + (" " + why.split("Assertion", 1)[1][:80] if why else ""))
            elif m := re.search(r"WARNING: ThreadSanitizer: (.*?) \(", l):
                block = lines[i + 1:i + 80]
                end = next((k for k, x in enumerate(block) if x.startswith("SUMMARY")), 79)
                block = block[:end]
                heads = [k for k, x in enumerate(block) if re.match(r"\s+(Write|Read|Previous|Atomic|Mutex|Cycle)", x)][:2]
                add(run, "  AND  ".join(ours(block[k + 1:k + 25]) for k in heads) or "outside our code", m[1])
            elif re.match(r"(?:==\d+==)?\s*(FATAL: |\w+Sanitizer:|\w+Sanitizer CHECK)", l) and "ABORTING" not in l: add(run, "the sanitizer itself", l.split("==")[-1][:200])
            elif "validation:" in l: add(run, "Vulkan", re.sub(r"0x[0-9a-f]+", "0x..", l.split("validation:", 1)[1].strip())[:220])
for (where, what), runs in found.items(): print(f"{where}: {what}   [{', '.join(f'{r}' + (f' x{n}' if n > 1 else '') for r, n in runs.items())}]")
print(f"{len(found)} faults" if found else "no fault")
sys.exit(bool(found))
