#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build a Windows x64 player installer on Linux using a local copy of the game assets."""
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CMAKE = "/usr/bin/cmake"
GUIDES = ["PLAY.txt", "NOTICES.txt", "LICENSE", "NOTICE", "ASSET-LICENSE.txt"]
ASSETS = """\
assets/art/arsenal.png
assets/art/burst.png
assets/art/city.png
assets/art/crown.png
assets/art/cryptids.png
assets/art/deck-props.png
assets/art/deck.png
assets/art/ember-banner.png
assets/art/ember-team.png
assets/art/ember-strays.png
assets/art/rexworth-banner.png
assets/art/rexworth-team.png
assets/art/rexworth-aim.png
assets/art/heat-seekers.png
assets/art/interceptor.png
assets/art/juju-banner.png
assets/art/juju-loot.png
assets/art/juju-team.png
assets/art/key-art.png
assets/art/nightfire-turn.png
assets/art/nightfire.png
assets/art/portraits.png
assets/art/powdur-banner.png
assets/art/powdur-team.png
assets/art/sectors.png
assets/art/swarm.png
assets/fonts/Inter-BlackItalic.ttf
assets/fonts/Inter-Bold.ttf
assets/fonts/JetBrainsMono-Bold.ttf
assets/fonts/OFL.txt
assets/audio/menu.mp3
assets/audio/combat-1.mp3
assets/audio/combat-2.mp3
assets/audio/combat-3.mp3
assets/audio/boss.mp3
""".split()
PAYLOAD = sorted(ASSETS + ["Mothfall.exe", *GUIDES])
SOURCES = {
    "SDL": ("https://www.libsdl.org/release/SDL2-2.32.10.tar.gz",
            "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165"),
    "freetype": ("https://codeload.github.com/freetype/freetype/tar.gz/refs/tags/VER-2-15-0",
                 "87c7f1f8699b91e89f773f7dcfa505b044e1dae67f62a55d4e29c3afdcac4fb8"),
    "libpng": ("https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v1.6.58",
               "a9d4df463d36a6e5f9c29bd6f4967312d17e996c1854f3511f833924eb1993cf"),
    "zlib": ("https://codeload.github.com/madler/zlib/tar.gz/refs/tags/v1.4",
             "4331355048e286908260fdbeaa0b8cf75ceaf2907c75855a093a6487c7032aaa"),
    "drmp3": ("https://raw.githubusercontent.com/mackron/dr_libs/"
              "dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h",
              "bd539c0cafee96a73b6075607aa3caae375ca1eda7eeb8479b87b33b16212570"),
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def read(name):
    path = ROOT / name
    require(path.resolve() == path and path.is_file(), "Missing or linked input " + name)
    return path.read_bytes()


def run(*args, **options):
    return sp.run(args, check=True, **options)


def version():
    text = read("CMakeLists.txt").decode()
    match = re.search(r"project\(Mothfall VERSION (\d+\.\d+\.\d+) LANGUAGES CXX\)", text)
    require(match, "Missing player version")
    return match.group(1)


def dependencies(cache, vendor):
    # Only fixed, verified sources are unpacked. Never compile files from a reused build tree.
    cache.mkdir(parents=True, exist_ok=True)
    vendor.mkdir()
    for name, (url, expected) in SOURCES.items():
        archive = cache / (name + ".src")
        require(not archive.is_symlink(), "Linked cache entry")
        if not archive.exists():
            print("Downloading", name, flush=True)
            with tempfile.TemporaryDirectory(dir=cache) as transfer:
                fresh = Path(transfer) / "source"
                run("curl", "-q", "-4fsSL", "--proto", "=https", "--retry", "2", "--max-time", "180",
                    "-o", fresh, url)
                require(digest(fresh.read_bytes()) == expected, "Download mismatch for " + name)
                fresh.replace(archive)
        require(archive.is_file() and digest(archive.read_bytes()) == expected, "Cache mismatch for " + name)
        if name == "drmp3":
            shutil.copyfile(archive, vendor / "dr_mp3.h")
            continue
        with tarfile.open(archive, "r:gz") as tar:
            top = {Path(item.name).parts[0] for item in tar}
            require(len(top) == 1, "Unexpected archive structure")
            tar.extractall(vendor, filter="data")
            (vendor / top.pop()).rename(vendor / name)


def icon(src):
    args = ["ffmpeg", "-v", "error", "-xerror", "-n", "-i", src / "assets/art/portraits.png"]
    sizes = (16, 24, 32, 48, 64, 128, 256)
    for _ in sizes:
        args.extend(("-map", "0:v:0"))
    for i, size in enumerate(sizes):
        opt = ":v:" + str(i)
        args.extend(("-filter" + opt, f"crop=520:520:12:58,scale={size}:{size}:flags=lanczos",
                     "-threads" + opt, "1", "-c" + opt, "bmp", "-pix_fmt" + opt, "bgra"))
    run(*args, "-map_metadata", "-1", "-bitexact", src / "windows/mothfall.ico")


def build(src, obj):
    run(CMAKE, "-G", "Ninja", "-S", src, "-B", obj, "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_TOOLCHAIN_FILE=" + str(src / "windows/mingw.cmake"), "-DBUILD_TESTING=ON")
    run(CMAKE, "--build", obj, "--parallel", "6", "--target",
        "mothfall", "playercheck", "savecheck", "soundcheck")


def inventory(folder):
    # All stages of setup share this exact allowlist, including repair and uninstall.
    entries = ["!macro ExtractFiles"]
    for sub in (".", "assets/art", "assets/audio", "assets/fonts"):
        target = "" if sub == "." else "\\" + sub.replace("/", "\\")
        entries.append('    SetOutPath "$Stage' + target + '"')
        entries.append("    IfErrors clean")
        if sub == "assets/audio":
            # The approved MP3 files are already compressed. Keep their original bytes.
            entries.append("    SetCompress off")
        for name in PAYLOAD:
            if str(Path(name).parent) == sub:
                entries.append('    File "payload/' + name + '"')
                entries.append("    IfErrors clean")
        if sub == "assets/audio":
            entries.append("    SetCompress auto")
    entries.extend(["!macroend", "!macro AllFiles operation base"])
    for name in PAYLOAD + ["Uninstall.exe"]:
        entries.append(r'    !insertmacro ${operation} "' + name.replace("/", "\\") + r'" "${base}"')
    entries.append("!macroend")
    data = ("\n".join(entries) + "\n").encode()
    put(folder / "inventory.nsh", data)


def package(src, obj, folder):
    folder.mkdir()
    put(folder / "setup.nsi", read("windows/setup.nsi"))
    shutil.copyfile(src / "windows/mothfall.ico", folder / "mothfall.ico")
    run("ffmpeg", "-v", "error", "-xerror", "-n", "-i", src / "assets/art/key-art.png",
        "-map_metadata", "-1", "-vf", "crop=492:941:1006:0,scale=164:314:flags=lanczos",
        "-frames:v", "1", "-bitexact", "-threads", "1", "-pix_fmt", "bgr24", folder / "wizard.bmp")
    payload = folder / "payload"
    size = 0
    for name in PAYLOAD:
        if name == "Mothfall.exe":
            data = (obj / "mothfall.exe").read_bytes()
        elif name in GUIDES:
            data = read("windows/" + name if name in ("PLAY.txt", "NOTICES.txt") else name).decode().replace("\n", "\r\n").encode("utf-8-sig")
        else:
            data = (src / name).read_bytes()
        put(payload / name, data)
        size += len(data)
    inventory(folder)
    release = version()
    run("makensis", "-NOCONFIG", "-V3", "-WX", "-DVERSION=" + release, "-DSIZE_KB=" + str(size // 1024 + 512),
        "setup.nsi", cwd=folder)
    return folder / f"Mothfall-Setup-{release}-x64.exe"


def main():
    os.environ["SOURCE_DATE_EPOCH"] = "1704067200"
    os.environ["TZ"] = "UTC"
    output = ROOT / "dist" / ("Mothfall-Setup-" + version() + "-x64.exe")
    require(not output.exists(), "Move the previous installer out of dist before building")
    output.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="mothfall-") as temp:
        work = Path(temp)
        src, obj = work / "source", work / "obj"
        for folder, extensions in (("src", {".cpp", ".hpp", ".inc"}),
                                   ("windows", {".cpp", ".hpp", ".cmake", ".rc", ".in"})):
            for path in (ROOT / folder).iterdir():
                if path.suffix in extensions:
                    name = path.relative_to(ROOT).as_posix()
                    put(src / name, read(name))
        for name in ["CMakeLists.txt", "check.cpp", *ASSETS]:
            put(src / name, read(name))
        icon(src)
        dependencies(ROOT / "deps", src / "vendor")
        build(src, obj)
        setup = package(src, obj, work / "setup")
        shutil.copyfile(setup, output)
    print(output.name, digest(output.read_bytes()))


if __name__ == "__main__":
    main()
