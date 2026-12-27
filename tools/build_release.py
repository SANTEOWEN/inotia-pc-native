#!/usr/bin/env python3
"""Builds a version to hand out: the Android APK, the PC zip and the update for the button in the
app. On Windows, build.bat in the main folder starts it.

usage: build_release.py [--version 1.12] [--notes "What is new"] [--publish] [--yes]

Needs two private files that must never be on GitHub, in the folder "releases", next to
build.bat or in Downloads:
  the APK of a version made before. The game's data and the icons are taken from it, and an update
                    is made for the phones that have it. It may have any file name.
  offline.keystore  the signing key. Android refuses an update that has another one.
The results go to "releases" too, and the next build starts from the newest APK there.
The name of the game, which these files get too, is in game-name.txt.

On Windows the compilers are downloaded once to %LOCALAPPDATA%\\inotia-build. Elsewhere set
ANDROID_SDK and ANDROID_NDK, and have cmake, ninja, java and MinGW-w64 installed.
"""
import argparse, glob, hashlib, json, os, re, shutil, struct, subprocess, sys, time, urllib.request, zipfile

SRC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RELEASES = os.path.join(SRC, "releases")
WINDOWS = os.name == "nt"
ABIS = ("arm64-v8a", "x86_64")
KEYSTORE = "offline.keystore"
PACKAGE = "com.inotia4.offline"  # stays as it is when the game gets another name: phones know the app by it
SPACE_NEEDED = 9 << 30
OLD_DATE = (1980, 1, 1, 0, 0, 0)

# name -> address, SHA-256, a file that must be there afterwards, folders that are not needed
TOOLS = {
    "ndk": ("https://dl.google.com/android/repository/android-ndk-r27d-windows.zip",
            "82094f53e66a76b6a9ec4fc35a5076091a92de3b91d13c5d4a7cfdb226304c59",
            "build/cmake/android.toolchain.cmake", ("simpleperf/", "shader-tools/", "sources/third_party/")),
    "build-tools": ("https://dl.google.com/android/repository/build-tools_r35.0.1_windows.zip",
                    "79748cb4ab64b61fa678af21639985c7e394d874a4e31f082f4026d5c57e01a3", "aapt2.exe", ()),
    "platform": ("https://dl.google.com/android/repository/platform-35_r02.zip",
                 "0988cacad01b38a18a47bac14a0695f246bc76c1b06c0eeb8eb0dc825ab0c8e0", "android.jar", ("data/",)),
    "jdk": ("https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.13%2B11/"
            "OpenJDK17U-jdk_x64_windows_hotspot_17.0.13_11.zip",
            "6b64255e1bd690b09a135d44ac6b0d6bd4490728a8bad81904941d2789d394c0", "bin/javac.exe", ()),
    "cmake": ("https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-windows-x86_64.zip",
              "d163cd3ab4959b0a53fa8988f2ddbd2e6c501658201e6a154386bad9dbe4f836", "bin/cmake.exe", ("doc/", "man/")),
    "ninja": ("https://github.com/ninja-build/ninja/releases/download/v1.12.1/ninja-win.zip",
              "f550fec705b6d6ff58f2db3c374c2277a37691678d6aba463adcbb129108467a", "ninja.exe", ()),
    "mingw": ("https://github.com/brechtsanders/winlibs_mingw/releases/download/13.2.0posix-17.0.6-11.0.1-ucrt-r5/"
              "winlibs-x86_64-posix-seh-gcc-13.2.0-mingw-w64ucrt-11.0.1-r5.zip",
              "3acf3721fa4ffd51b49d27c35d1e59adbc5fc17268b84c247a1121fc2389154a", "bin/gcc.exe", ()),
}


class Stop(Exception):
    """What went wrong, in words for the person."""


def say(text):
    print(f"\n==== {text}", flush=True)


def run(args, log=None, **options):
    """Runs a program. Its output goes to the end of the file `log`, or is returned."""
    r = subprocess.run([str(a) for a in args], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace", **options)
    if log:
        with open(log, "a", encoding="utf-8") as f:
            f.write(r.stdout)
    if r.returncode:
        lines = r.stdout.splitlines()
        errors = [l for l in lines if re.search(r"\berror\b|undefined (reference|symbol)", l, re.I)]
        print("\n".join(errors[:15] or lines[-25:]))
        raise Stop(f"{os.path.basename(str(args[0]))} failed, see above."
                   + (f" All of its output is in {log}" if log else ""))
    return r.stdout


def git(*args):
    """The output of git, or None when it fails or is not installed."""
    try:
        r = subprocess.run(["git", "-C", SRC, *args], capture_output=True, text=True, encoding="utf-8",
                           errors="replace")
    except OSError:
        return None
    return r.stdout.strip() if r.returncode == 0 else None


# ---- the compilers ----------------------------------------------------------------------------


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while block := f.read(1 << 20):
            h.update(block)
    return h.hexdigest()


def download(url, digest, path):
    if os.path.exists(path) and sha256(path) == digest:
        return
    part = path + ".part"
    for left in (2, 1, 0):
        try:
            with urllib.request.urlopen(url, timeout=60) as r, open(part, "wb") as f:
                total, done, shown = int(r.headers.get("Content-Length", 0)), 0, -1
                while block := r.read(1 << 20):
                    f.write(block)
                    done += len(block)
                    percent = done * 100 // total if total else 0
                    if percent != shown:
                        print(f"\r  {done >> 20} of {total >> 20} MB ({percent}%) ", end="", flush=True)
                        shown = percent
            print()
            if sha256(part) == digest:
                os.replace(part, path)
                return
            problem = "it is not the expected file"
        except OSError as e:
            problem = e
        print(f"  The download failed: {problem}." + (" Trying again." if left else ""))
        time.sleep(3)
    raise Stop(f"Could not download {url}\nCheck the internet connection and run this again.")


def unpack(archive, folder, skip):
    """Without the one folder that everything in the archive is in."""
    with zipfile.ZipFile(archive) as z:
        names = [i for i in z.infolist() if not i.is_dir()]
        tops = {i.filename.split("/")[0] for i in names}
        cut = len(tops.pop()) + 1 if len(tops) == 1 and "/" in names[0].filename else 0
        base = os.path.abspath(folder)
        if WINDOWS:
            base = "\\\\?\\" + base  # paths can be longer than 260 characters
        for i in names:
            name = i.filename[cut:]
            if name.startswith(tuple(skip)) if skip else False:
                continue
            target = os.path.join(base, *name.split("/"))
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with z.open(i) as a, open(target, "wb") as b:
                shutil.copyfileobj(a, b, 1 << 20)


def work_folder():
    root = os.environ.get("INOTIA_BUILD_DIR")
    if not root and WINDOWS:
        root = os.path.join(os.environ.get("LOCALAPPDATA", "C:\\"), "inotia-build")
        if " " in root or not root.isascii():  # the NDK does not like it
            root = "C:\\inotia-build"
    root = os.path.abspath(root or os.path.join(SRC, "build", "release"))
    os.makedirs(root, exist_ok=True)
    return root


class Tools:
    def __init__(self, root):
        exe = ".exe" if WINDOWS else ""
        if WINDOWS:
            at = {name: self.fetch(root, name) for name in TOOLS}
            self.sdk_tools, self.jar, self.ndk = at["build-tools"], os.path.join(at["platform"], "android.jar"), at["ndk"]
            self.cmake, self.ninja = os.path.join(at["cmake"], "bin", "cmake.exe"), os.path.join(at["ninja"], "ninja.exe")
            self.java, self.javac = (os.path.join(at["jdk"], "bin", n) for n in ("java.exe", "javac.exe"))
            mingw = os.path.join(at["mingw"], "bin")
            self.strip = os.path.join(mingw, "strip.exe")
            self.pc = {"CMAKE_C_COMPILER": os.path.join(mingw, "gcc.exe"),
                       "CMAKE_CXX_COMPILER": os.path.join(mingw, "g++.exe"),
                       "CMAKE_RC_COMPILER": os.path.join(mingw, "windres.exe")}
            os.environ["PATH"] = mingw + os.pathsep + os.environ["PATH"]
            os.environ["JAVA_HOME"] = at["jdk"]
        else:
            sdk, self.ndk = os.environ.get("ANDROID_SDK"), os.environ.get("ANDROID_NDK")
            if not sdk or not self.ndk:
                raise Stop("Set ANDROID_SDK and ANDROID_NDK.")
            self.sdk_tools = sorted(glob.glob(os.path.join(sdk, "build-tools", "*")))[-1]
            self.jar = os.path.join(sorted(glob.glob(os.path.join(sdk, "platforms", "android-*")))[-1], "android.jar")
            self.cmake, self.ninja, self.java, self.javac = "cmake", "ninja", "java", "javac"
            prefix = "x86_64-w64-mingw32-"
            self.strip = prefix + "strip"
            self.pc = {"CMAKE_SYSTEM_NAME": "Windows", "CMAKE_C_COMPILER": prefix + "gcc-posix",
                       "CMAKE_CXX_COMPILER": prefix + "g++-posix", "CMAKE_RC_COMPILER": prefix + "windres",
                       "CMAKE_FIND_ROOT_PATH": "/usr/x86_64-w64-mingw32",
                       "CMAKE_FIND_ROOT_PATH_MODE_LIBRARY": "ONLY", "CMAKE_FIND_ROOT_PATH_MODE_INCLUDE": "ONLY",
                       "CMAKE_FIND_ROOT_PATH_MODE_PACKAGE": "ONLY"}
        self.aapt2 = os.path.join(self.sdk_tools, "aapt2" + exe)
        self.android_strip = glob.glob(os.path.join(self.ndk, "toolchains", "llvm", "prebuilt", "*", "bin",
                                                    "llvm-strip" + exe))[0]

    @staticmethod
    def fetch(root, name):
        url, digest, proof, skip = TOOLS[name]
        folder = os.path.join(root, "tools", name)
        mark = os.path.join(folder, ".complete")
        if os.path.exists(mark) and open(mark).read() == digest:
            return folder
        if shutil.disk_usage(root).free < SPACE_NEEDED and name == "ndk":
            raise Stop(f"The first build needs about {SPACE_NEEDED >> 30} GB of free space on the drive of {root}")
        say(f"Getting {name} (only the first time)")
        os.makedirs(os.path.join(root, "downloads"), exist_ok=True)
        archive = os.path.join(root, "downloads", url.split("/")[-1].replace("%2B", "+"))
        download(url, digest, archive)
        print("  Unpacking...", flush=True)
        shutil.rmtree(folder, ignore_errors=True)
        unpack(archive, folder, skip)
        if not os.path.exists(os.path.join(folder, *proof.split("/"))):
            raise Stop(f"{proof} is missing in {archive}")
        with open(mark, "w") as f:
            f.write(digest)
        os.remove(archive)
        return folder

    def java_jar(self, jar, *args):
        return run([self.java, "-jar", os.path.join(self.sdk_tools, "lib", jar), *args])


# ---- what there is already ----------------------------------------------------------------------


def places():
    return [RELEASES, SRC, os.path.join(os.path.expanduser("~"), "Downloads")]


def game_name():
    with open(os.path.join(SRC, "game-name.txt"), encoding="utf-8") as f:
        return f.readline().strip()


def file_name():
    """The name of the game as the beginning of a file name: "Inotia 4" gives inotia4."""
    return re.sub(r"[^a-z0-9]+", "-", re.sub(r" +(?=\d)", "", game_name().lower())).strip("-") or "game"


def version_of(tools, apk):
    m = re.search(r"name='([^']*)' versionCode='(\d+)' versionName='([^']*)'",
                  run([tools.aapt2, "dump", "badging", apk]))
    if m[1] != PACKAGE:
        raise Stop(f"{apk} is another app.")
    return int(m[2]), m[3]


def find_key(given):
    paths = [given] if given else [os.path.join(p, KEYSTORE) for p in places()]
    for path in paths:
        if os.path.isfile(path):
            return path
    raise Stop(f"The signing key {KEYSTORE} was not found. Put it into {RELEASES}\n"
               "Without it, phones would refuse the new version as an update.")


def find_apks(given):
    apks = [given] if given else [a for p in places() for a in glob.glob(os.path.join(glob.escape(p), "*.apk"))]
    apks = [a for a in apks if os.path.isfile(a)]
    if not apks:
        raise Stop(f"No earlier version was found. Put the newest APK of the game into {RELEASES}")
    return apks


def newest_apk(tools, apks):
    best = None
    for apk in apks:
        try:
            found = (*version_of(tools, apk), apk)
        except (Stop, TypeError):
            continue  # another app, or damaged
        if best is None or found[0] > best[0]:
            best = found
    if best is None:
        raise Stop(f"No earlier version was found that can be read. Put the newest APK of the game into {RELEASES}")
    return best


def published():
    """latest.json of the update button as it is on GitHub, or None."""
    if git("fetch", "-q", "origin", "+refs/heads/updates:refs/remotes/origin/updates") is None:
        return None
    text = git("show", "origin/updates:latest.json")
    return json.loads(text) if text else None


def older_codes(index, base_code):
    """The versions that have the same data as the base, so that one update is good for all."""
    if index is None:
        return []
    codes = {index["versionCode"]}
    for patch in index["patches"]:
        codes |= set(patch["from"])
    if len(index["patches"]) != 1 or base_code not in codes:
        return []
    return sorted(codes - {base_code})


def next_name(name):
    parts = name.split(".")
    if not parts[-1].isdigit():
        return name + ".1"
    return ".".join(parts[:-1] + [str(int(parts[-1]) + 1)])


# ---- building -------------------------------------------------------------------------------------


def configure(tools, folder, source, log, options):
    flags = [f"-D{k}={v.replace(os.sep, '/')}" for k, v in options.items()]
    run([tools.cmake, "-S", source, "-B", folder, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={tools.ninja}",
         "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF", "-DINOTIA_FETCH_SDL2=ON", *flags], log)


def compile_android(tools, root):
    """The native library for each kind of phone."""
    libs = {}
    for abi in ABIS:
        folder, log = os.path.join(root, "android-" + abi), os.path.join(root, f"android-{abi}.log")
        say(f"Compiling the Android version ({abi})")
        open(log, "w").close()
        configure(tools, folder, SRC, log, {
            "CMAKE_TOOLCHAIN_FILE": os.path.join(tools.ndk, "build", "cmake", "android.toolchain.cmake"),
            "ANDROID_ABI": abi, "ANDROID_PLATFORM": "android-21", "ANDROID_STL": "c++_static"})
        run([tools.cmake, "--build", folder, "--target", "main"], log)
        libs[abi] = os.path.join(folder, "libmain-stripped.so")
        run([tools.android_strip, "-o", libs[abi], os.path.join(folder, "libmain.so")])
    return libs


def make_apk(tools, root, libs, base, code, name, key, out):
    say("Making the APK")
    stage = os.path.join(root, "stage")
    shutil.rmtree(stage, ignore_errors=True)
    res = os.path.join(stage, "res")
    shutil.copytree(os.path.join(SRC, "android", "res"), res, copy_function=shutil.copyfile)
    with open(os.path.join(res, "values", "name.xml"), "w", encoding="utf-8") as f:
        label = game_name().replace("&", "&amp;").replace("<", "&lt;").replace("'", "\\'")
        f.write(f'<resources>\n    <string name="app_name">{label}</string>\n</resources>\n')
    icons = {}
    with zipfile.ZipFile(base) as z:  # what belongs to Com2uS comes from the version before
        data = {n: z.read(n) for n in ("assets/data.version", "assets/data.zip")}
        for n in z.namelist():
            if re.fullmatch(r"res/mipmap-\w+-v4/ic_launcher\w*\.png", n):
                icons[n] = z.read(n)
    for n, content in icons.items():
        path = os.path.join(stage, *n.replace("-v4/", "/").split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(content)
    os.makedirs(os.path.join(res, "mipmap-anydpi-v26"))
    with open(os.path.join(res, "mipmap-anydpi-v26", "ic_launcher.xml"), "w") as f:
        f.write('<?xml version="1.0" encoding="utf-8"?>\n'
                '<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">\n'
                '    <background android:drawable="@mipmap/ic_launcher_background" />\n'
                '    <foreground android:drawable="@mipmap/ic_launcher_foreground" />\n'
                '</adaptive-icon>\n')
    linked, gen, classes = (os.path.join(stage, n) for n in ("linked.apk", "gen", "classes"))
    run([tools.aapt2, "compile", "--dir", res, "-o", os.path.join(stage, "res.zip")])
    run([tools.aapt2, "link", "-I", tools.jar, "--manifest", os.path.join(SRC, "android", "AndroidManifest.xml"),
         "--min-sdk-version", "21", "--target-sdk-version", "34", "--version-code", code, "--version-name", name,
         "--java", gen, "-o", linked, os.path.join(stage, "res.zip")])

    sdl = os.path.join(root, "android-" + ABIS[0], "_deps", "sdl2-src", "android-project", "app", "src", "main", "java")
    sources = [f for d in (sdl, os.path.join(SRC, "android", "java"), gen)
               for f in glob.glob(os.path.join(glob.escape(d), "**", "*.java"), recursive=True)]
    listing = os.path.join(stage, "sources.txt")
    with open(listing, "w", encoding="utf-8") as f:
        f.writelines('"%s"\n' % s.replace("\\", "/") for s in sources)
    os.makedirs(classes)
    run([tools.javac, "-nowarn", "-encoding", "UTF-8", "-source", "8", "-target", "8", "-classpath", tools.jar,
         "-d", classes, "@" + listing])
    jar = os.path.join(stage, "classes.jar")
    with zipfile.ZipFile(jar, "w") as z:
        for f in sorted(glob.glob(os.path.join(glob.escape(classes), "**", "*.class"), recursive=True)):
            z.write(f, os.path.relpath(f, classes).replace(os.sep, "/"))
    run([tools.java, "-cp", os.path.join(tools.sdk_tools, "lib", "d8.jar"), "com.android.tools.r8.D8", "--release",
         "--min-api", "21", "--lib", tools.jar, "--output", stage, jar])

    packed = os.path.join(stage, "packed.apk")
    with zipfile.ZipFile(linked) as a, zipfile.ZipFile(packed, "w") as b:
        def add(n, content, method=zipfile.ZIP_DEFLATED):
            info = zipfile.ZipInfo(n, OLD_DATE)
            info.compress_type = method
            if method == zipfile.ZIP_STORED:  # Android maps these: they begin at a multiple of 4, as from zipalign
                begin = b.fp.tell() + 30 + len(n.encode()) + 6
                info.extra = struct.pack("<HHH", 0xd935, 2 + -begin % 4, 4) + bytes(-begin % 4)
            b.writestr(info, content)

        for i in a.infolist():  # an icon must be the same to the byte, or it would be in the update
            add(i.filename, icons.get(i.filename) or a.read(i), i.compress_type)
        for n, content in data.items():
            add(n, content, zipfile.ZIP_STORED)
        with open(os.path.join(stage, "classes.dex"), "rb") as f:
            add("classes.dex", f.read())
        for abi, lib in libs.items():
            with open(lib, "rb") as f:
                add(f"lib/{abi}/libmain.so", f.read())
    tools.java_jar("apksigner.jar", "sign", "--ks", key, "--ks-pass", "pass:android", packed)

    def signer(apk):
        text = tools.java_jar("apksigner.jar", "verify", "--print-certs", apk)
        return re.search(r"certificate SHA-256 digest: (\w+)", text)[1]

    if signer(packed) != signer(base):
        raise Stop(f"{key} is not the key that {base} was signed with.\n"
                   "Phones would refuse this version as an update, so it was not finished.")
    shutil.copyfile(packed, out)


def make_pc(tools, root, name, notes, out):
    folder, log = os.path.join(root, "pc"), os.path.join(root, "pc.log")
    say("Compiling the PC version")
    open(log, "w").close()
    configure(tools, folder, SRC, log, tools.pc)
    run([tools.cmake, "--build", folder, "--target", "inotia4", "assetx"], log)
    inside = file_name()
    with open(os.path.join(SRC, "tools", "windows", "README.txt"), encoding="utf-8") as f:
        readme = f.read().replace("@GAME_NAME@", game_name())
    if f"New in {name}:" not in readme:
        readme = readme.replace("\nNew in ", f"\nNew in {name}:\n{notes}\nNew in ", 1)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for program in ("inotia4.exe", "assetx.exe"):
            made = [f for f in glob.glob(os.path.join(glob.escape(folder), "**", program), recursive=True)]
            stripped = os.path.join(root, program)
            run([tools.strip, "-o", stripped, made[0]])
            z.write(stripped, f"{inside}/{program}")
        with open(os.path.join(SRC, "tools", "windows", "play.bat"), encoding="utf-8") as f:
            z.writestr(f"{inside}/play.bat", f.read().replace("\n", "\r\n"))
        z.writestr(f"{inside}/README.txt", readme.replace("\n", "\r\n"))
        z.write(os.path.join(SRC, "third_party", "silver", "Silver.ttf"), f"{inside}/fonts/Silver.ttf")


def patch_notes(name, new=None):
    """What patch-notes.txt says about a version, or None. The game shows that file in its settings.
    With `new` it is written there first."""
    path = os.path.join(SRC, "patch-notes.txt")
    with open(path, encoding="utf-8") as f:
        text = f.read()
    if new:
        text = f"Version {name}\n- {new}\n\n{text}"
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    m = re.search(rf"^Version {re.escape(name)}\n(.*?)(?=^Version |\Z)", text, re.M | re.S)
    return m[1].strip() if m else None


def make_update(tools, apk, base, also, notes, folder):
    say("Making the update for the button in the app")
    shutil.rmtree(folder, ignore_errors=True)
    print(run([sys.executable, os.path.join(SRC, "android", "make-update.py"), apk, folder, "--aapt2", tools.aapt2,
               "--notes", notes, "--from", base, "--also", *also]).strip())


def publish(root, folder, name):
    """Puts the update on the branch `updates`, and the commits of the current branch on theirs."""
    branch = git("rev-parse", "--abbrev-ref", "HEAD")
    tree = os.path.join(root, "updates")
    say("Sending it to GitHub")
    print("If a GitHub sign-in window opens, sign in there.", flush=True)
    git("worktree", "remove", "--force", tree)
    shutil.rmtree(tree, ignore_errors=True)
    git("worktree", "prune")
    if git("worktree", "add", "-q", "--detach", tree, "origin/updates") is None:
        raise Stop("The branch updates could not be opened, so nothing was sent.")
    try:
        for old in glob.glob(os.path.join(glob.escape(tree), "*.patch")):
            os.remove(old)
        for f in os.listdir(folder):
            shutil.copy(os.path.join(folder, f), tree)
        run(["git", "-C", tree, "add", "-A"])
        if run(["git", "-C", tree, "status", "--porcelain"]).strip():  # else it is there already
            run(["git", "-C", tree, "commit", "-q", "-m", f"Version {name}"])
        if subprocess.run(["git", "-C", SRC, "push", "origin", branch]).returncode:
            raise Stop("GitHub did not take the code. If it says \"rejected\", GitHub has commits that you do\n"
                       "not have: run \"git pull\" in this folder, then build again. The update was not sent.")
        if subprocess.run(["git", "-C", tree, "push", "origin", "HEAD:updates"]).returncode:
            raise Stop("GitHub took the code but not the update. Run this again.")
    finally:
        git("worktree", "remove", "--force", tree)
    print(f"DONE. The update button finds version {name} in a few minutes.")


# ---- all of it --------------------------------------------------------------------------------------


def ask(text, default=""):
    try:
        return input(text).strip() or default
    except EOFError:
        return default


def main():
    p = argparse.ArgumentParser(description="Builds the APK, the PC zip and the update.")
    p.add_argument("--version", help="name of the new version")
    p.add_argument("--notes", help="what is new, shown by the update button")
    p.add_argument("--base", help="the earlier APK (default: the newest one there is)")
    p.add_argument("--key", help="the signing key")
    p.add_argument("--publish", action="store_true", help="send the code and the update to GitHub")
    p.add_argument("--yes", action="store_true", help="ask nothing")
    a = p.parse_args()

    key, apks = find_key(a.key), find_apks(a.base)
    root = work_folder()
    tools = Tools(root)
    base_code, base_name, base = newest_apk(tools, apks)
    index = published()
    code = max(base_code, index["versionCode"] if index else 0) + 1
    say(f"{game_name()}: new version")
    print(f"Made from:       {git('log', '-1', '--format=%h %s') or SRC}")
    changed = git("status", "--porcelain", "--untracked-files=no")
    if changed:
        print("                 and your changes that are not committed yet")
    print(f"Earlier version: {base_name} ({base})")
    if index is None:
        print("GitHub could not be asked for the newest version. That only matters for the update button.")
    elif index["versionCode"] > base_code:
        print(f"The update button has a newer one: {index['versionName']}. That is fine.")
    name = a.version or (next_name(base_name) if a.yes else
                         ask(f"Name of the new version [{next_name(base_name)}]: ", next_name(base_name)))
    if not re.fullmatch(r"[0-9A-Za-z][0-9A-Za-z._-]*", name):
        raise Stop("A version name has only letters, digits, dots and dashes, such as 1.12")
    notes = patch_notes(name)
    if notes is None:
        notes = patch_notes(name, a.notes or ("" if a.yes else ask("What is new, in one line: "))
                            or f"Version {name}.")
    elif a.notes:
        notes = a.notes
    else:
        print("The notes for players are those in patch-notes.txt.")

    os.makedirs(RELEASES, exist_ok=True)
    apk = os.path.join(RELEASES, f"{file_name()}-{name}.apk")
    pc = os.path.join(RELEASES, f"{file_name()}-pc-{name}.zip")
    update = os.path.join(RELEASES, "update")
    if os.path.exists(apk):
        raise Stop(f"{apk} exists already. Take another version name.")
    start = time.time()
    make_pc(tools, root, name, notes, pc)
    libs = compile_android(tools, root)
    made = os.path.join(root, "new.apk")
    make_apk(tools, root, libs, base, code, name, key, made)
    make_update(tools, made, base, older_codes(index, base_code), notes, update)
    shutil.move(made, apk)  # only now: the next build starts from what is there
    say(f"Version {name} is ready ({(time.time() - start) / 60:.0f} minutes)")
    print(f"  Android: {apk}\n  PC:      {pc}\n"
          "Do not put these two or the signing key on GitHub: the APK holds the game's data.")
    if index is None:
        return
    if not a.publish and not a.yes:
        print("\nTry it first. Then, to offer it through the update button, your code and the update have to go\n"
              "to GitHub. You can do it now, or later by building again.")
        if changed:
            print("Your changes that are not committed are in this version, but will not be sent.")
        a.publish = ask("Send it to GitHub now? Type yes, or press Enter for no: ").lower() in ("yes", "y")
    if a.publish:
        publish(root, update, name)


if __name__ == "__main__":
    try:
        main()
    except Stop as e:
        print(f"\nSTOPPED. {e}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nSTOPPED.")
        sys.exit(1)
