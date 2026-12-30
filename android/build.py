#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build the offline Android player on Linux with a caller-supplied signing key."""
import argparse
import os
from pathlib import Path
import runpy
import shutil
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
# Reuse the desktop port's pinned source hashes and exact list of distributable assets.
shared = runpy.run_path(str(ROOT / "windows/build.py"))
read, put, run = (shared[k] for k in ("read", "put", "run"))
version = shared["version"]()
sdk = Path(os.environ["ANDROID_HOME"]).resolve()
tools = sdk / "build-tools/35.0.1"
ndk = sdk / "ndk/28.2.13676358"
jar = sdk / "platforms/android-35/android.jar"
abis = ("arm64-v8a", "x86_64")


def native(work, abi):
    obj = work / abi
    run("/usr/bin/cmake", "-S", ROOT, "-B", obj, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF",
        "-DCMAKE_TOOLCHAIN_FILE=" + str(ndk / "build/cmake/android.toolchain.cmake"),
        "-DANDROID_ABI=" + abi, "-DANDROID_STL=c++_static", "-DANDROID_PLATFORM=android-26",
        "-DVENDOR=" + str(work / "vendor"))
    run("/usr/bin/cmake", "--build", obj, "--parallel", "8", "--target", "mothfall")


def package(work, out, key, password):
    vendor = work / "vendor"
    java = vendor / "SDL/android-project/app/src/main/java"
    classes, dex = work / "classes", work / "dex"
    classes.mkdir()
    dex.mkdir()
    run("javac", "-g:none", "-encoding", "UTF-8", "--release", "8",
        "-classpath", jar, "-d", classes, *sorted(java.rglob("*.java")))
    run(tools / "d8", "--release", "--min-api", "26", "--lib", jar,
        "--output", dex, *sorted(classes.rglob("*.class")))

    payload = work / "payload"
    for name in shared["ASSETS"]:
        put(payload / name, read(name))
    legal = payload / "legal"
    for name in ("LICENSE", "NOTICE", "ASSET-LICENSE.txt"):
        put(legal / name, read(name))
    for name, path in {"SDL.txt": "SDL/LICENSE.txt", "PNG.txt": "libpng/LICENSE",
                       "zlib.txt": "zlib/LICENSE", "FTL.txt": "freetype/docs/FTL.TXT"}.items():
        shutil.copyfile(vendor / path, legal / name)
    mp3 = (vendor / "dr_mp3.h").read_bytes()
    put(legal / "dr_mp3.txt", mp3[mp3.index(b"This software is available as a choice"):])
    for name in ("NOTICE", "NOTICE.toolchain"):
        shutil.copyfile(ndk / name, legal / ("NDK-" + name + ".txt"))

    res = work / "res"
    icon = res / "drawable-xxxhdpi/icon.png"
    icon.parent.mkdir(parents=True)
    run("ffmpeg", "-v", "error", "-xerror", "-n", "-i", payload / "assets/art/portraits.png",
        "-vf", "crop=520:520:12:58,scale=192:192:flags=lanczos", "-map_metadata", "-1",
        "-bitexact", "-frames:v", "1", "-threads", "1", icon)
    manifest = work / "AndroidManifest.xml"
    put(manifest, read("android/AndroidManifest.xml").replace(b"@VERSION@", version.encode()))
    resources, apk = work / "compiled.zip", work / "base.apk"
    run(tools / "aapt2", "compile", "--dir", res, "-o", resources)
    run(tools / "aapt2", "link", "-I", jar, "--manifest", manifest, "-A", payload,
        "-0", "mp3", "-0", "png", "-o", apk, resources)
    strip = ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
    with zipfile.ZipFile(apk, "a") as archive:
        archive.writestr(zipfile.ZipInfo("classes.dex"), (dex / "classes.dex").read_bytes())
        for abi in abis:
            for lib in ("libmain.so", "sdl/libSDL2.so"):
                binary = work / abi / lib
                run(strip, "--strip-all", "-o", work / "stripped", binary)
                archive.writestr(zipfile.ZipInfo(f"lib/{abi}/{binary.name}"), (work / "stripped").read_bytes())
    aligned = work / "aligned.apk"
    run(tools / "zipalign", "-P", "16", "4", apk, aligned)
    run(tools / "apksigner", "sign", "--ks", key, "--ks-pass", "file:" + str(password),
        "--v4-signing-enabled", "false", "--out", out, aligned)
    run(tools / "zipalign", "-c", "-P", "16", "4", out)
    run(tools / "apksigner", "verify", "--verbose", "--print-certs", out)
    print(out.name, shared["digest"](out.read_bytes()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--keystore", type=Path, required=True)
    parser.add_argument("--password-file", type=Path, required=True)
    args = parser.parse_args()
    os.environ.update(SOURCE_DATE_EPOCH="1704067200", TZ="UTC")
    out = ROOT / "dist" / f"Mothfall-{version}-android.apk"
    out.parent.mkdir(exist_ok=True)
    shared["require"](not out.exists(), "Move the previous APK out of dist before building")
    with tempfile.TemporaryDirectory(prefix="mothfall-", dir=ROOT / "dist") as folder:
        work = Path(folder)
        shared["dependencies"](ROOT / "deps", work / "vendor")
        # The pinned SDL Android driver normally takes up to three seconds
        # to notice a lost pad. Shorten only its device scan interval.
        driver = work / "vendor/SDL/src/joystick/android/SDL_sysjoystick.c"
        source = driver.read_text()
        interval = "timeout = SDL_GetTicks() + 3000;"
        shared["require"](source.count(interval) == 1, "Review SDL gamepad polling interval")
        driver.write_text(source.replace(interval, "timeout = SDL_GetTicks() + 200; /* Mothfall gamepad scan */"))
        for abi in abis:
            native(work, abi)
        package(work, work / out.name, args.keystore, args.password_file)
        (work / out.name).rename(out)


if __name__ == "__main__":
    main()
