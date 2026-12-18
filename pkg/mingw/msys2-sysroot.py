#!/usr/bin/env python3
"""Download MSYS2 UCRT64 packages (and their dependencies) into a sysroot.

Used to cross-compile the HandBrake-Adw GTK frontend for Windows on Linux:
libhb is built with HandBrake's own mingw-w64 UCRT toolchain, and GTK4,
libadwaita and GStreamer come prebuilt from MSYS2 (same UCRT/libstdc++ ABI).

    msys2-sysroot.py SYSROOT PACKAGE...

The packages end up in SYSROOT/ucrt64. pkg-config files are rewritten so
their prefix points inside the sysroot.
"""

import io
import os
import re
import sys
import tarfile
import urllib.request

REPO = "https://repo.msys2.org/mingw/ucrt64/"
PREFIX = "mingw-w64-ucrt-x86_64-"


def fetch(url):
    req = urllib.request.Request(url, headers={"User-Agent": "handbrake-adw-ci"})
    with urllib.request.urlopen(req, timeout=120) as r:
        return r.read()


def decompress_zst(data):
    import subprocess
    return subprocess.run(["zstd", "-dc"], input=data, capture_output=True,
                          check=True).stdout


def load_db():
    """Return {name: {"filename", "depends", "provides"}} from ucrt64.db."""
    raw = fetch(REPO + "ucrt64.db")
    if raw[:4] == b"\x28\xb5\x2f\xfd":  # zstd magic
        raw = decompress_zst(raw)
    pkgs, provides = {}, {}
    with tarfile.open(fileobj=io.BytesIO(raw)) as tar:
        for m in tar.getmembers():
            if not m.name.endswith("/desc"):
                continue
            text = tar.extractfile(m).read().decode()
            fields, key = {}, None
            for line in text.splitlines():
                if line.startswith("%") and line.endswith("%"):
                    key = line.strip("%")
                    fields[key] = []
                elif line and key:
                    fields[key].append(line)
            name = fields["NAME"][0]
            pkgs[name] = {
                "filename": fields["FILENAME"][0],
                "depends": fields.get("DEPENDS", []),
            }
            for p in fields.get("PROVIDES", []):
                provides[re.split(r"[<>=]", p)[0]] = name
    return pkgs, provides


def resolve(pkgs, provides, wanted):
    order, seen = [], set()
    stack = list(wanted)
    while stack:
        dep = re.split(r"[<>=]", stack.pop())[0]
        name = dep if dep in pkgs else provides.get(dep)
        if name is None:
            if not dep.startswith(PREFIX):
                continue  # msys runtime packages: not needed for cross builds
            sys.exit(f"msys2-sysroot: unknown package {dep}")
        if name in seen:
            continue
        seen.add(name)
        order.append(name)
        stack.extend(pkgs[name]["depends"])
    return order


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sysroot = os.path.abspath(sys.argv[1])
    wanted = [p if p.startswith(PREFIX) else PREFIX + p for p in sys.argv[2:]]
    pkgs, provides = load_db()
    names = resolve(pkgs, provides, wanted)
    print(f"msys2-sysroot: {len(names)} packages")
    os.makedirs(sysroot, exist_ok=True)
    for name in sorted(names):
        fn = pkgs[name]["filename"]
        print("  ", fn)
        data = fetch(REPO + fn)
        if fn.endswith(".zst"):
            data = decompress_zst(data)
        with tarfile.open(fileobj=io.BytesIO(data)) as tar:
            members = [m for m in tar.getmembers() if m.name.startswith("ucrt64/")]
            tar.extractall(sysroot, members=members, filter="tar")

    # Point pkg-config files at the sysroot.
    pcdir = os.path.join(sysroot, "ucrt64", "lib", "pkgconfig")
    root = os.path.join(sysroot, "ucrt64")
    for pc in os.listdir(pcdir) if os.path.isdir(pcdir) else []:
        path = os.path.join(pcdir, pc)
        with open(path) as f:
            text = f.read()
        text = re.sub(r"^prefix=.*$", f"prefix={root}", text, flags=re.M)
        text = text.replace("=/ucrt64", "=" + root)
        with open(path, "w") as f:
            f.write(text)


if __name__ == "__main__":
    main()
