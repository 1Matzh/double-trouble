"""Offline MoVE v19 inventory. Hash matches are candidates, not node semantics."""
import json
import sys
import zlib
import struct
from pathlib import Path
from collections import Counter
from build_clips import joaat

sys.path.insert(0, str(Path(".dev/vise-anim").resolve()))
from mrf_inspect import parse_mrf


def graphs(archive, index):
    with index.open() as src:
        rows = list(map(json.loads, src))
    bases = {r["hash"]: r["offset"] for r in rows if r["type"] == "rpf"}
    with archive.open("rb") as f:
        for r in rows:
            if r["type"] != "mrf":
                continue
            f.seek(bases[r["path"].split("/")[1][:-4]] + r["offset"] + r["lead"])
            raw = b"".join(zlib.decompress(f.read(c+p)) for c,p,_ in r["chunk_stored"])
            graph = parse_mrf(raw)
            start = len(raw) - graph["sizeB"] - graph["node_bytes"]
            yield r, graph, raw[start:start + graph["node_bytes"]]


def clip_records(nodes, graph, lookup):
    """Observed v19 pattern only. Do not assume every type 11 is a clip."""
    signals = {s["hash"] for s in graph["sigs"]}
    records = []
    for off in range(0, len(nodes) - 23, 4):
        kind, slot, label, mask, count, signal, repeat = struct.unpack_from("<HH5I", nodes, off)
        if (kind, mask, count) != (11, 0x5555, 2) or signal not in signals or label != repeat:
            continue
        records.append(dict(offset=off, slot=slot, signal=f"{signal:08x}",
                            label=lookup.get(label, f"{label:08x}")))
    return records


def investigate():
    labels = set("""locomotion loco move movement player ped human idle walk run sprint sit
        walk_fast run_fast walk_start run_start walk_stop run_stop idle_turn strafe
        crouch standing sprinting moving speed velocity phase cycle time rate direction
        speed_normalized move_speed move_direction move_phase gait stride step
        walk_to_run run_to_walk start stop turn lean heading forward backward
        stance_neutral stance_left_wide stance_right_wide armed shortarm longarm
        pistol weapon aim aiming combat reload fire left right left_arm right_arm
        bonemask_armonly_l bonemask_armonly_r skel_l_hand skel_r_hand
        skel_l_foot skel_r_foot skel_l_clavicle skel_r_clavicle
        akimbo dual_wield dualwield offhand""".split())
    labels |= {name.replace("_","") for name in labels}
    index = Path(".dev/animdicts.tsv")
    for line in (index.read_text().splitlines() if index.exists() else []):
        name = line.split("\t")[1]
        if name.startswith("gameplay@locomotion@"):
            labels.add(name)
            labels.update(name.split("@"))
    lookup = {joaat(name):name for name in sorted(labels)}
    # Scan byte offsets, as some node payloads are not word-aligned.
    unpack = struct.Struct("<I").unpack_from
    result = []
    for row, g, nodes in graphs(Path(sys.argv[1]), Path(".dev/anim060.jsonl")):
        hits = Counter(lookup[h] for i in range(len(nodes)-3)
                       if (h := unpack(nodes, i)[0]) in lookup)
        result.append(dict(file=row["hash"], id=row["joaat"], name=f'{g["name_hash"]:08x}',
            bytes=len(nodes), signals=len(g["sigs"]), matches=hits,
            records=clip_records(nodes, g, lookup),
            known_signals=[lookup[s["hash"]] for s in g["sigs"] if s["hash"] in lookup],
            tables=[lookup[h] for h in g["arrA"]+g["arrB"] if h in lookup]))
    Path(".dev/move-report.json").write_text(json.dumps(result, indent=2))
    print("Validated",len(result),"graphs. Header matches",sum(r['name']==r['id'] for r in result))
    for r in result:
        if {"walk","run"} <= r["matches"].keys():
            print(r["id"], r["bytes"], r["matches"], r["records"])


if __name__ == "__main__":
    investigate()
