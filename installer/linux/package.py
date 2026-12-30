#!/usr/bin/env python3
"""Builds Subspace and puts it in an AppImage. Runs in the container that the Dockerfile here makes:

    docker build -t subspace-linux installer/linux
    docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/src" subspace-linux /src/installer/linux/package.py

The AppImage and the debug symbols go to build/appimage.
"""
import argparse
import os
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
PREFIX = Path("/opt/gtk")

# Every system has these, or can't show a window at all
SYSTEM = re.compile(r"(linux-vdso|ld-linux.*|lib(c|m|dl|pthread|rt|resolv|util|X11|X11-xcb|xcb|xcb-.*|Xau|Xdmcp|GL|EGL|GLX|"
                    r"OpenGL|GLdispatch|gbm|drm|asound))\.so\..*")
# The system's drivers use these too, so its own go first: launcher.c
SPARE = re.compile(r"lib(wayland-client|stdc\+\+|gcc_s|z|zstd|lzma|expat|ffi|xml2|tinfo|elf|bsd|md|GLESv2)\.so\..*")
# What GTK's OpenGL loader opens by itself, and ends the program if it isn't there
OPENED = [Path("/usr/lib/x86_64-linux-gnu/libGLESv2.so.2")]


def run(*cmd, **kw):
    print("+", *cmd, flush=True)
    return subprocess.run([str(c) for c in cmd], check=True, **kw)


def build(what, tree, config, jobs):
    if not (tree / "build.ninja").exists():
        # glibc 2.35 doesn't have P_PIDFD yet, and GCC 11 warns about more than later ones
        run("cmake", "--preset", f"{what}-linux", "-B", tree,
            "-DCMAKE_C_FLAGS=-DP_PIDFD=3 -Wno-error=maybe-uninitialized", cwd=ROOT / what)
    run("cmake", "--build", tree, "--config", config, "-j", jobs)


def libraries(program):
    """The shared libraries a program uses, and those that they use."""
    out = subprocess.run(["ldd", str(program)], check=True, capture_output=True, text=True).stdout
    if "not found" in out:
        raise SystemExit(out)
    return {m[1]: Path(m[2]) for m in re.finditer(r"^\s*(\S+) => (/\S+)", out, re.M)}


def strip(src, dst, symbols):
    """Installs a program without its debug symbols, which go in a file that a debugger finds."""
    symbols.mkdir(parents=True, exist_ok=True)
    debug = symbols / f"{dst.name}.debug"
    run("objcopy", "--only-keep-debug", src, debug)
    run("objcopy", "--strip-debug", f"--add-gnu-debuglink={debug}", src, dst)
    dst.chmod(0o755)


def licenses(out, libs):
    out.mkdir(parents=True)
    # the same as for Windows
    script = (ROOT / ".github/package.ps1").read_text()
    table = re.search(r"\$licenses = \[ordered\]@\{(.*?)^\}", script, re.S | re.M)[1]
    for name, path in re.findall(r'"([^"]+)"\s*=\s*"([^"]+)"', table):
        shutil.copyfile(ROOT / path, out / f"{name}.txt")
    table = re.search(r"\$sources = \[ordered\]@\{(.*?)^\}", script, re.S | re.M)[1]
    for name, path in re.findall(r'"([^"]+)"\s*=\s*"([^"]+)"', table):
        text = (ROOT / path).read_text()
        notice = re.search(r"/\*(?:(?!\*/)[\s\S])*?Copyright[\s\S]*?\*/|(?:^//.*\n)*//.*Copyright.*\n(?:^//.*\n)*", text, re.M)
        if not notice:
            raise SystemExit(f"No copyright notice in {path}")
        (out / f"{name}.txt").write_text(notice[0] + "\n")
    apache = re.search(r"[ \t]*Apache License\s+Version 2\.0[\s\S]*?END OF TERMS AND CONDITIONS",
                       (ROOT / "lib/cx/3rdparty/mbedtls/LICENSE").read_text())
    with (out / "pcg.txt").open("a") as f:
        f.write("\n" + apache[0] + "\n")

    # those of the libraries that come with it
    packages = set()
    for path in libs:
        if PREFIX in path.parents:
            continue
        names = subprocess.run(["dpkg", "-S", str(path.resolve()), str(path)], capture_output=True, text=True).stdout
        found = re.match(r"([^:]+):", names) or re.match(
            r"([^:]+):", subprocess.run(["dpkg", "-S", "*/" + path.resolve().name], capture_output=True, text=True).stdout)
        if not found:
            raise SystemExit(f"No package has {path}")
        packages.add(found[1])
    for name in sorted(packages):
        shutil.copyfile(f"/usr/share/doc/{name}/copyright", out / f"{name}.txt")
    for d in sorted((PREFIX / "licenses").iterdir()):
        files = sorted(d.iterdir())
        (out / f"{d.name}.txt").write_text("\n\n".join(f.read_text(errors="replace") for f in files))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--config", default="Release", choices=["Debug", "RelWithDebInfo", "Release"])
    ap.add_argument("--out", type=Path, default=ROOT / "build/appimage")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count())
    args = ap.parse_args()

    out = args.out.resolve()
    main_tree, game_tree, app = out / "subspace", out / "game", out / "AppDir"
    build("game", game_tree, args.config, args.jobs)
    build("subspace", main_tree, args.config, args.jobs)

    shutil.rmtree(app, ignore_errors=True)
    (app / "usr/bin").mkdir(parents=True)
    (app / "usr/lib/spare").mkdir(parents=True)

    exe = app / "usr/bin/subspace"
    strip(main_tree / args.config / "subspace", exe, out / "symbols")
    strip(game_tree / args.config / "libsubspacegame.so", app / "usr/bin/libsubspacegame.so", out / "symbols")
    run(main_tree / "tools" / args.config / "mkdat", app / "usr/bin/subspace.dat", ROOT / "data")
    run("gcc", "-O2", "-Wall", "-Wextra", "-o", app / "AppRun", HERE / "launcher.c", "-ldl")

    bundled = []
    for name, path in sorted({**libraries(exe), **{p.name: p for p in OPENED}}.items()):
        if SYSTEM.fullmatch(name):
            continue
        spare = SPARE.fullmatch(name)
        dst = app / "usr/lib/spare" / name / name if spare else app / "usr/lib" / name
        dst.parent.mkdir(exist_ok=True)
        shutil.copyfile(path.resolve(), dst)
        dst.chmod(0o755)
        run("strip", "--strip-unneeded", dst)
        run("patchelf", "--set-rpath", "$ORIGIN/../.." if spare else "$ORIGIN", dst)
        bundled.append(path)
        print(f"{'spare' if spare else 'own':6}{name}")
    run("patchelf", "--set-rpath", "$ORIGIN/../lib", exe)

    schemas = app / "usr/share/glib-2.0/schemas"
    schemas.mkdir(parents=True)
    for f in (PREFIX / "share/glib-2.0/schemas").glob("org.gtk.gtk4.*.xml"):
        shutil.copy(f, schemas)
    run("glib-compile-schemas", "--strict", schemas)

    shutil.copy(HERE / "subspace.desktop", app)
    run("desktop-file-validate", app / "subspace.desktop")
    shutil.copy(ROOT / "site/icon.svg", app / "subspace.svg")
    (app / ".DirIcon").symlink_to("subspace.svg")
    shutil.copy(ROOT / "COPYING", app / "COPYING.txt")
    licenses(app / "licenses", bundled)

    image, fs = out / "Subspace-x86_64.AppImage", out / "image.squashfs"
    run("mksquashfs", app, fs, "-noappend", "-root-owned", "-comp", "zstd", "-Xcompression-level", "19", "-b", "1M", "-quiet",
        "-no-progress", "-processors", args.jobs)
    with image.open("wb") as f:
        f.write(Path("/opt/appimage/runtime").read_bytes())
        f.write(fs.read_bytes())
    fs.unlink()
    image.chmod(0o755)
    print(image, image.stat().st_size)


if __name__ == "__main__":
    main()
