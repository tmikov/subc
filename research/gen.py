import os, subprocess, sys, json
from concurrent.futures import ThreadPoolExecutor
SUBC = "/home/tmikov/work/subc/cmake-build-debug/src/subc"
R = "/tmp/p5research"
targets = {"x86": ([], ["gcc"], "sweep-x86.txt"),
           "a64": (["--target=aarch64-linux-gnu"], ["aarch64-linux-gnu-gcc"], "sweep-a64.txt")}
for t, (sargs, cc, sw) in targets.items():
    names = [l.split()[1] for l in open(f"{R}/{sw}") if l.startswith("same ")]
    d = f"{R}/pp/{t}"; os.makedirs(d, exist_ok=True)
    def one(i_n):
        i, n = i_n
        src = f"{d}/{i}.c"; out = f"{d}/{i}.i"
        open(src, "w").write(f"#include <{n}>\n")
        p = subprocess.run([SUBC] + sargs + ["-E", src], capture_output=True, text=True)
        open(out, "w").write(p.stdout)
        q = subprocess.run(cc + ["-std=gnu11", "-fsyntax-only", "-x", "cpp-output", out], capture_output=True, text=True)
        qc = subprocess.run(["clang"] + (["--target=aarch64-linux-gnu"] if t == "a64" else []) + ["-std=gnu11", "-fsyntax-only", "-x", "cpp-output", out], capture_output=True, text=True)
        return dict(i=i, name=n, subc=p.returncode, gcc=q.returncode, clang=qc.returncode,
                    gccerr=q.stderr[:400], clangerr=qc.stderr[:400])
    with ThreadPoolExecutor(16) as ex:
        res = list(ex.map(one, enumerate(names)))
    json.dump(res, open(f"{R}/pp/{t}.json", "w"), indent=0)
    print(t, len(res), "subc fail", sum(r["subc"] != 0 for r in res), "gcc rej", sum(r["gcc"] != 0 for r in res), "clang rej", sum(r["clang"] != 0 for r in res))
