"""Build left-arm loops from the local 1.0.2.1 shortarm clips."""
from pathlib import Path
import json
import math
import shutil
import subprocess
import sys

WORK = Path(".dev/clipstudy")
NAME = "double_trouble_es9_left"
READER = ["cargo", "run", "-q", "--offline", "--manifest-path", "tools/clip_reader/Cargo.toml"]


def error(a, b):
    dot = math.fsum(x*y for x, y in zip(a, b))
    dot /= math.hypot(*a)*math.hypot(*b)
    return math.degrees(2*math.acos(min(1, abs(dot))))


def joaat(name):
    h = 0
    for c in name.encode():
        h = ((h+c)*1025) & 0xffffffff
        h ^= h >> 6
    h = (h*9) & 0xffffffff
    return ((h ^ (h >> 11))*32769) & 0xffffffff


def cycle(name):
    curves = {}
    for line in (WORK/f"{name}.arms").read_text().splitlines():
        k, bone, *q = line.split()
        keys = curves.setdefault(bone, [])
        if not bone.startswith(("skel_l_", "skel_r_")) or len(keys) != int(k):
            raise ValueError(line)
        keys.append(list(map(float, q)))
    n = len(curves["skel_r_hand"])
    if len(curves) != 38 or any(len(keys) != n for keys in curves.values()):
        raise ValueError("incomplete arms")
    # Use all three authored walk strides. The run interval is one stride
    # with matching endpoints. Keep the right arm in the source timeline only.
    if n != {"idle":184, "walk":94, "run":79, "aim":71}[name]:
        raise ValueError(f"unexpected {name} source length {n}")
    a, b, shift = {"idle":(0,183,0), "walk":(0,93,16),
                   "run":(11,27,8), "aim":(70,71,0)}[name]
    tracks = []
    for bone, keys in curves.items():
        if not bone.startswith("skel_l_"):
            continue
        loop = keys[a:b]
        if shift:
            loop = loop[shift:]+loop[:shift]
        if name == "aim":
            # Hold the final one-handed sight pose, never replay the draw.
            loop = loop * 30
        tracks.append(dict(bone=bone, kind="boneRotation", keyframes=loop+[loop[0]]))
    return dict(name=name, tracks=tracks)


def verify(path, clips):
    data = subprocess.check_output(READER+["--", str(path)], text=True)
    decoded = {}
    for line in data.splitlines():
        tag, *vals = line.split()
        if tag == "clip":
            name, duration = vals
            print(name, duration)
            tracks = decoded.setdefault(name.split("/")[-1].split(".")[0], {})
        else:
            tracks.setdefault(int(tag), []).append(list(map(float, vals)))
    for clip in clips:
        actual = decoded[clip["name"]]
        expected = {joaat(track["bone"]) for track in clip["tracks"]}
        if len(expected) != 19 or set(actual) != expected:
            raise ValueError("unexpected tracks outside the left arm")
        peak = 0
        for tr in clip["tracks"]:
            keys = actual[joaat(tr["bone"])]
            for a, b in zip(tr["keyframes"], keys, strict=True):
                if not 0.9999 < math.hypot(*b) < 1.0001:
                    raise ValueError(b)
                peak = max(peak, error(a,b))
        print(clip["name"], "max decoded error (deg)", peak)
        if peak > 0.1:
            raise ValueError("rotation precision")


if __name__ == "__main__":
    subprocess.run(READER, check=True)
    subprocess.run([Path("tools/mirror_clips.cmd")], check=True)
    clips = [cycle(name) for name in ("idle", "walk", "run", "aim")]
    spec = WORK/"dt.vanim.json"
    spec.write_text(json.dumps(dict(dict=NAME, fps=30, clips=clips)))
    # Writer 0674cd57 omits the block header from index_end. These blocks
    # have no payload after the indices. SixNG counts from the header start.
    writer = Path(".dev/vise-anim/zcd_write.py").read_text(encoding="utf8")
    marker = "len(params),\n        len(data),"
    if writer.count(marker) != 1:
        raise ValueError("review zcd_write block layout")
    fixed = WORK/"write_sixng.py"
    fixed.write_text(writer.replace(marker, "len(params),\n        32 + len(data),"), encoding="utf8")
    subprocess.run([sys.executable, "-I", fixed,
                    "--spec", spec, "--out", WORK], check=True)
    path = WORK/"addon"/(NAME+".zcd")
    subprocess.run([sys.executable, "-I", ".dev/vise-anim/zcd_inspect.py", path], check=True)
    verify(path, clips)
    dest = Path("runtime-vodka/dt-stream/addon") if "--install" in sys.argv else WORK/"verified"
    dest.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(path, dest/path.name)

