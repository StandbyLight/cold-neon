#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""What goes with a version of COLD NEON: the package, its installer page, the source, the licences -> build/release/cold-neon-VERSION/

   python3 fm1/release.py          (after a commit; it builds the firmware first)

The installer page is Felucca's own (felucca/web/installer.html): only the version and the package are put in here. What talks to the FM-1 is pinned (CODE)."""
import base64, hashlib, json, re, shutil, subprocess, sys
import build as B
HERE, FEL = B.HERE, B.FEL
CODE = "17810914de35fb9c"      # the page's scripts, but for the package


def main():
    if subprocess.run(["git", "status", "--porcelain"], cwd=HERE, capture_output=True, text=True).stdout.strip():
        sys.exit("commit first: the source that goes with it is what is committed")
    B.main()
    v, name = B.VERSION, f"cold-neon-{B.VERSION}"
    out = HERE / "build/release" / name
    shutil.rmtree(out, ignore_errors=True)
    (out / "LICENSES").mkdir(parents=True)
    raw = (B.OUT / f"{name}.fwsc").read_bytes()
    (out / f"{name}.fwsc").write_bytes(raw)
    subprocess.run(["git", "archive", f"--prefix={name}/", "-o", out / f"{name}-src.tar.gz", "HEAD"], cwd=HERE, check=True)
    pic = lambda n: "data:image/webp;base64," + base64.b64encode((HERE / f"docs/img/install-{n}.webp").read_bytes()).decode()
    s = (FEL / "web/installer.html").read_text(encoding="utf-8")
    if hashlib.sha256("".join(re.findall(r"<script.*?</script>", s, re.S)).encode()).hexdigest()[:16] != CODE:
        sys.exit("the installer's code has changed: rehearse it (test/rehearse.mjs), then change CODE")
    src = json.loads((HERE / "docs/where.json").read_text())["source"]
    s = s.replace("@SOURCE@", f'<a href="{src}" target="_blank" rel="noopener" style="color:inherit">{src.removeprefix("https://")}</a>' if src else f"{name}-src.tar.gz, beside this page").replace("@BACK@", pic("back")).replace("@TITLE@", pic("title")).replace("@V@", v).replace("@META@", json.dumps({"version": v, "product": B.IDENT, "pkg": "data:application/octet-stream;base64," + base64.b64encode(raw).decode()}))
    (out / "INSTALL-COLD-NEON.html").write_text(s, encoding="utf-8")
    for f in ("Apache-2.0.txt", "MPL-2.0-felucca-bsp.txt", "OFL-InterTight.txt", "OFL-DotGothic16.txt"):
        shutil.copy(HERE / "LICENSES" / f, out / "LICENSES" / f)
    shutil.copy(HERE / "LICENSES/CC0-1.0.txt", out / "LICENSES/CC0-1.0.txt")
    shutil.copy(FEL / "bsp/NOTICE", out / "LICENSES/NOTICE-felucca-bsp.txt")
    shutil.copy(HERE / "LICENSE", out / "LICENSE")
    shutil.copy(FEL / "tools/fm1_install.py", out / "fm1_install.py")
    for f in ("INSTALL.md", "CREDITS.md"):
        (out / f).write_text((HERE / "fm1" / f).read_text(encoding="utf-8").replace("@V@", v), encoding="utf-8")
    fs = sorted(p for p in out.rglob("*") if p.is_file())
    (out / "SHA256SUMS").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(out)}\n" for p in fs))
    print(out, len(fs), "files")


main()
