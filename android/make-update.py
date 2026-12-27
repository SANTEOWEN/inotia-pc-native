#!/usr/bin/env python3
"""Makes an update for the button "Check for update" of the Android app (Updater.java).

usage: make-update.py NEW.apk FOLDER [--notes TEXT] --from OLD.apk [OLD.apk ...] [--also CODE ...]

The notes are those of the version in patch-notes.txt, unless TEXT is given.

Writes FOLDER/latest.json and one patch for all the old versions that have the same data. The
folder's content goes to the address in android/res/values/strings.xml, as it is.

A patch is the new APK without what the installed one already has. All numbers are big-endian:
  "I4PATCH1", u32 number of parts, then for each part
  u16 length and name of a file in the installed APK, u64 offset in that file, u64 length
  an empty name: `length` bytes of the new APK follow
Only files that are stored without compression can be named. The game's data and icons belong to
Com2uS and must never be in a patch, so this stops when something new in them is not known to be
from this project (OWN).
"""
import argparse, hashlib, json, os, re, struct, subprocess, sys, zipfile

OWN = ("fonts/Silver.ttf",)  # in data.zip


def raw_range(apk, info):
    """Where the bytes of a zip entry lie in the file."""
    n, m = struct.unpack("<HH", apk[info.header_offset + 26:info.header_offset + 30])
    start = info.header_offset + 30 + n + m
    return start, start + info.compress_size


def inner_files(data):
    """name -> (start, end) of the local header and content of each file of a zip, in order."""
    import io
    z = zipfile.ZipFile(io.BytesIO(data))
    infos = sorted(z.infolist(), key=lambda i: i.header_offset)
    ends = [i.header_offset for i in infos[1:]] + [z.start_dir]
    return [(i.filename, i.header_offset, e) for i, e in zip(infos, ends)], z.start_dir


def split_data(name, new, old):
    """data.zip has changed: its files that are the same come from the old one."""
    parts = []
    files, end = inner_files(new)
    known = {n: old[a:b] for n, a, b in inner_files(old)[0]}
    where = {n: a for n, a, b in inner_files(old)[0]}
    for n, a, b in files:
        if known.get(n) == new[a:b]:
            if parts and parts[-1][0] == name and parts[-1][1] + parts[-1][2] == where[n]:
                parts[-1][2] += b - a
            else:
                parts.append([name, where[n], b - a])
        elif n.removeprefix("./") in OWN:
            parts.append(["", 0, new[a:b]])
        else:
            sys.exit(f"{name}: {n} is new or changed, and not known to be free of the game's data")
    return parts + [["", 0, new[end:]]]


def make_patch(new_path, old_path):
    new, old = open(new_path, "rb").read(), open(old_path, "rb").read()
    zn, zo = zipfile.ZipFile(new_path), zipfile.ZipFile(old_path)
    old_infos = {i.filename: i for i in zo.infolist()}
    parts, at = [], 0
    for info in sorted(zn.infolist(), key=lambda i: i.header_offset):
        name = info.filename
        if info.compress_type != zipfile.ZIP_STORED or not (name.endswith(".png") or name == "assets/data.zip"):
            continue
        a, b = raw_range(new, info)
        before = old_infos.get(name)
        if before is None or before.compress_type != zipfile.ZIP_STORED:
            sys.exit(f"{old_path} has no {name}")
        c, d = raw_range(old, before)
        parts.append(["", 0, new[at:a]])
        if new[a:b] == old[c:d]:
            parts.append([name, 0, b - a])
        elif name == "assets/data.zip":
            parts += split_data(name, new[a:b], old[c:d])
        else:
            sys.exit(f"{name} has changed")
        at = b
    parts.append(["", 0, new[at:]])
    out = [b"I4PATCH1", struct.pack(">I", len(parts))]
    for name, offset, what in parts:
        text = name.encode()
        length = what if name else len(what)
        out.append(struct.pack(">H", len(text)) + text + struct.pack(">QQ", offset, length))
        if not name:
            out.append(what)
    patch = b"".join(out)
    if apply_patch(patch, old, old_infos) != new:
        sys.exit("the patch does not give the new APK")
    return patch


def apply_patch(patch, old, old_infos):
    out, at = [], 12
    for _ in range(struct.unpack(">I", patch[8:12])[0]):
        n = struct.unpack(">H", patch[at:at + 2])[0]
        name = patch[at + 2:at + 2 + n].decode()
        offset, length = struct.unpack(">QQ", patch[at + 2 + n:at + 18 + n])
        at += 18 + n
        if name:
            a = raw_range(old, old_infos[name])[0] + offset
            out.append(old[a:a + length])
        else:
            out.append(patch[at:at + length])
            at += length
    return b"".join(out)


def badging(apk, aapt2):
    if not aapt2:
        tools = os.path.join(os.environ["ANDROID_SDK"], "build-tools")
        aapt2 = os.path.join(tools, sorted(os.listdir(tools))[-1], "aapt2")
    text = subprocess.run([aapt2, "dump", "badging", apk], check=True, capture_output=True, text=True, encoding="utf-8").stdout
    m = re.search(r"versionCode='(\d+)' versionName='([^']*)'", text)
    return int(m[1]), m[2]


# The versions up to 1.14.3 show "notes" and can get stuck when the phone does not ask; later ones show "news"
HELP = ('If your phone stays at "Android will now ask you to confirm the update" and nothing comes up, tap Cancel '
        "and install the new APK by hand over this game. Do not uninstall it: your saves are kept.\n\n")


def notes_of(name):
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "patch-notes.txt")
    text = open(path, encoding="utf-8").read()
    m = re.search(rf"^Version {re.escape(name)}\n(.*?)(?=^Version |\Z)", text, re.M | re.S)
    return m[1].strip() if m else f"Version {name}."


def main():
    p = argparse.ArgumentParser()
    p.add_argument("new")
    p.add_argument("folder")
    p.add_argument("--notes")
    p.add_argument("--from", dest="old", nargs="*", default=[])
    p.add_argument("--also", nargs="*", type=int, default=[],
                   help="version codes with the same data as the first OLD.apk, which gets their patch too")
    p.add_argument("--aapt2", help="the program, instead of the one in ANDROID_SDK")
    a = p.parse_args()
    code, name = badging(a.new, a.aapt2)
    new = open(a.new, "rb").read()
    notes = a.notes or notes_of(name)
    index = {"versionCode": code, "versionName": name, "notes": HELP + notes, "news": notes,
             "apkSha256": hashlib.sha256(new).hexdigest(), "patches": []}
    os.makedirs(a.folder, exist_ok=True)
    patches = {}  # content -> old version codes
    for old in a.old:
        old_code = badging(old, a.aapt2)[0]
        if old_code >= code:
            sys.exit(f"{old} is not older than {a.new}")
        codes = patches.setdefault(make_patch(a.new, old), [])
        codes.append(old_code)
        if old == a.old[0]:
            codes += [c for c in a.also if c < code and c != old_code]
    for f in os.listdir(a.folder):  # an app that has just read the old index tries again
        if f.endswith(".patch"):
            os.remove(os.path.join(a.folder, f))
    for patch, codes in patches.items():
        file = f"inotia4-{min(codes)}-to-{code}.patch"
        with open(os.path.join(a.folder, file), "wb") as f:
            f.write(patch)
        index["patches"].append({"from": sorted(codes), "file": file, "size": len(patch),
                                 "sha256": hashlib.sha256(patch).hexdigest()})
        print(f"{file}: {len(patch)} bytes, for versions {sorted(codes)}")
    with open(os.path.join(a.folder, "latest.json"), "w", newline="\n") as f:
        json.dump(index, f, indent=1)
        f.write("\n")


main()
