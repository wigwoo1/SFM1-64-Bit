"""Verify the extracted owned x64 trace services against pinned old x86 runs."""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
TEST = Path("D:/SFM64-development-tests")
RECEIPT = TEST / "20261128-world-engine-registered-hull/verify-fjqammn6/results.json"
SPATIAL = TEST / "20261128-static-prop-hull-spatial/verify-mkkm1ila/results.json"
CLIP = TEST / "20261128-registered-static-prop-hull-clip/verify-t76dgu9n/results.json"
SCOPE = ROOT.parent / "outputs/studio-vcollide-read-20261016/verification-gr1jjsch/results.json"
GAME = Path("F:/SteamLibrary/steamapps/common/SourceFilmmaker/game")
RECEIPT_SHA = "e13ae72e954801ba9c64b88ef64a2355ce0051b32345bb35ee652463f37eec8e"
RAY_SHA = "264b7c180bcf0d5c49a920eab837a6026b6de260a40ae73863893a5c89a0325f"


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def load(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def closure():
    files = {}

    def visit(path):
        path = path.resolve()
        name = path.relative_to(ROOT).as_posix()
        if name in files:
            return
        files[name] = sha(path)
        text = path.read_text(encoding="utf-8-sig")
        for include in re.findall(r'^\s*#include\s*"([^"\r\n]+)"', text, re.M):
            visit(path.parent / include)

    for name in [
        "verify_registered_hull_trace_services.py",
        "derive_registered_hull_trace_services.py",
        "probe_registered_hull_trace_services.cpp",
        "world_registered_hull_trace_services_fixture.h",
        "source_registered_static_hull_trace_candidate.h",
        "build_registered_hull_trace_services_x64.cmd",
        "x64_fsin_cos.asm",
        "pe_image.py",
    ]:
        visit(ROOT / name)
    return files


def main(directory):
    directory = directory.resolve()
    if not directory.is_relative_to(TEST.resolve()):
        raise RuntimeError("verification output must be on D:/SFM64-development-tests")
    directory.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix="verify-", dir=directory))
    frozen = closure()
    (run / "frozen-source.local.json").write_text(json.dumps(frozen, indent=2) + "\n")

    assert sha(RECEIPT) == RECEIPT_SHA, "accepted combined receipt hash changed"
    accepted = load(RECEIPT)
    for name, digest in accepted["source_sha256"].items():
        path = ROOT / name
        assert sha(path) == digest, ("accepted source changed", name)
    for path, digest in accepted["guards"].items():
        assert sha(path) == digest, ("accepted source/build guard changed", path)
    for path, digest in accepted["original_sha256"].items():
        assert sha(path) == digest, ("read-only original fixture pin changed", path)
    assert len(accepted["original_sha256"]) == 145
    assert sha(accepted["builds"]["x64"]["executable"]) == accepted["builds"]["x64"]["sha256"]
    assert accepted["builds"]["x64"]["sha256"] == "389067096ace915d6d95d5200cbbf27713a3fb7a4490aa5c09b1ac0fb13b9d71"
    assert accepted["builds"]["x64"]["warnings"] == 0
    spatial, clip, scope = load(SPATIAL), load(CLIP), load(SCOPE)
    for receipt in (spatial, clip):
        for name, digest in receipt["source_sha256"].items():
            assert sha(ROOT / name) == digest, ("prior accepted source changed", name)
        for build in receipt["builds"].values():
            assert sha(build["executable"]) == build["sha256"]
    deps = load(ROOT.parent / "publication/stage/docs/build-status.json")["editor_source_dependencies"]
    assert len(deps) == 543 and all(sha(ROOT.parent / name) == digest for name, digest in deps.items())

    manifest = SPATIAL.parent / "models.local.txt"
    manifest_lines = manifest.read_text(encoding="utf-8").splitlines()
    assert len(manifest_lines) == 79 * 4
    permutation = RECEIPT.parent / "private-permutation.local.bin"
    assert sha(permutation) == "35e914e111dddaa8e76930d29c4c2f46156130b7f2d00ff7734274cb947adbe6"
    bsp = GAME / "tf_movies/maps/mtt_soldier.bsp"
    assert sha(bsp) == accepted["original_sha256"][str(bsp)]

    # Authenticate both pinned native x86 repeats and their five semantic streams.
    suffixes = {
        "physics": ("native-physics", 9632 * 92),
        "events": ("native-events", None),
        "enumerated-rays": ("native-enumerated-rays", 9632 * 80),
        "leaves": ("native-leaves", None),
        "registration": ("native-registration", 145 * 64),
    }
    baselines = {}
    for profile in (0, 1):
        profile_rows = [r for r in accepted["runs"] if r["profile"] == profile and r["architecture"] == "x86"]
        assert len(profile_rows) == 2
        canonical = None
        for row in profile_rows:
            base = Path(row["output"])
            assert sha(str(base) + ".rays") == RAY_SHA
            streams = {}
            for key, (suffix, expected_length) in suffixes.items():
                native_path = Path(str(base) + "." + suffix)
                owned_path = Path(str(base) + ".owned-" + key)
                raw = native_path.read_bytes()
                assert raw == owned_path.read_bytes(), ("accepted native/owned reference mismatch", profile, key)
                assert hashlib.sha256(raw).hexdigest() == row["streams"][key]
                if expected_length is not None:
                    assert len(raw) == expected_length
                streams[key] = raw
            if canonical is None:
                canonical = streams
            else:
                assert streams == canonical, ("pinned original repeats differ", profile)
        baselines[profile] = canonical

    build = subprocess.run(
        ["cmd", "/c", str(ROOT / "build_registered_hull_trace_services_x64.cmd"), str(run)],
        capture_output=True,
        text=True,
        timeout=240,
    )
    (run / "build-wrapper.local.log").write_text(build.stdout + build.stderr, encoding="utf-8")
    assert build.returncode == 0, build.stdout + build.stderr
    build_log = (run / "x64-build.log").read_text(errors="replace")
    asm_log = (run / "asm-build.log").read_text(errors="replace")
    assert not re.search(r"\bwarning\b|\berror\b", build_log + asm_log, re.I), build_log + asm_log
    exe = run / "registered_hull_trace_services_x64.exe"
    image = exe.read_bytes()
    pe = struct.unpack_from("<I", image, 60)[0]
    assert image[pe:pe + 4] == b"PE\0\0"
    assert struct.unpack_from("<H", image, pe + 4)[0] == 0x8664
    assert struct.unpack_from("<H", image, pe + 24)[0] == 0x20B

    counts = Counter()
    runs = []
    for profile in (0, 1):
        repeat_streams = []
        for repeat in (1, 2):
            output = run / f"profile{profile}-x64-{repeat}.bin"
            env = os.environ.copy()
            env.update(SFM64_SCENE_MANIFEST=str(manifest), SFM64_MIXED_ENTITY_PROFILE=str(profile))
            proc = subprocess.run(
                [str(exe), "-", str(bsp), str(permutation), str(output)],
                capture_output=True,
                text=True,
                env=env,
                timeout=300,
            )
            Path(str(output) + ".local.log").write_text(proc.stdout + proc.stderr, encoding="utf-8")
            assert proc.returncode == 0, (profile, repeat, proc.returncode, proc.stdout, proc.stderr)
            result = json.loads(proc.stdout)
            assert result["cases"] == 9632 and result["finish_cases"] == 36
            assert sha(str(output) + ".rays") == RAY_SHA
            streams = {}
            for name in suffixes:
                streams[name] = Path(str(output) + ".owned-" + name).read_bytes()
                assert streams[name] == baselines[profile][name], ("new x64 extracted replay mismatch", profile, repeat, name)
            assert len(streams["physics"]) == 9632 * 92
            assert len(streams["registration"]) == 145 * 64
            repeat_streams.append(streams)
            runs.append({
                "profile": profile,
                "architecture": "x64",
                "repeat": repeat,
                "output": str(output),
                "streams": {key: hashlib.sha256(value).hexdigest() for key, value in streams.items()},
                "cases": result["cases"],
                "finish_cases": result["finish_cases"],
            })
        assert repeat_streams[0] == repeat_streams[1], ("x64 repeat nondeterminism", profile)
        trace_stream = repeat_streams[0]["physics"]
        leaf_stream = repeat_streams[0]["leaves"]
        events = repeat_streams[0]["events"]
        counts["queries"] += 9632
        for offset in range(0, len(trace_stream), 92):
            trace = trace_stream[offset:offset + 92]
            entity = struct.unpack_from("<Q", trace, 80)[0]
            box = struct.unpack_from("<I", trace, 88)[0]
            counts["prop_winners"] += bool(box)
            counts["world_winners"] += bool(entity and not box)
            counts["misses"] += not entity
            counts["startsolid"] += bool(trace[55])
            counts["allsolid"] += bool(trace[54])
        assert len(leaf_stream) % 212 == 0
        for offset in range(0, len(leaf_stream), 212):
            row = leaf_stream[offset:offset + 212]
            case, entity = struct.unpack_from("<2I", row)
            assert case < 9632 and 1 <= entity <= 485
            leaf_trace = row[116:208]
            dispatch = struct.unpack_from("<I", row, 208)[0]
            counts["prop_clips"] += 1
            counts["physics_dispatches"] += dispatch
            counts["leaf_hits"] += bool(struct.unpack_from("<f", leaf_trace, 44)[0] < 1 or leaf_trace[54] or leaf_trace[55])
        pos = 0
        event_counts = Counter()
        for _ in range(9632):
            n = struct.unpack_from("<I", events, pos)[0]
            pos += 4
            for _ in range(n):
                kind, entity = struct.unpack_from("<2I", events, pos)
                pos += 8
                assert 1 <= entity <= 485
                event_counts[kind] += 1
        assert pos == len(events) and event_counts[1] and event_counts[3]
        assert (event_counts[4] > 0) if profile else (event_counts[4] == 0)
        counts["predicate_calls"] += event_counts[4]
    assert counts["prop_winners"] and counts["world_winners"] and counts["misses"] and counts["leaf_hits"]
    assert closure() == frozen, "new source closure changed during build/replay"
    for path, digest in accepted["original_sha256"].items():
        assert sha(path) == digest
    assert all(sha(ROOT.parent / name) == digest for name, digest in deps.items())
    builds = {
        "registered_hull_trace_services_x64": {
            "executable": str(exe),
            "sha256": sha(exe),
            "machine": "0x8664",
            "magic": "0x20b",
            "warnings": 0,
        }
    }
    result = {
        "status": "VERIFIED OWNED X64 REGISTERED HULL TRACE SERVICE EXTRACTION",
        "reference_receipt": {"path": str(RECEIPT), "sha256": RECEIPT_SHA},
        "reference_architecture": "old accepted native x86; new owned x64 replay, not a new native run",
        "coverage": dict(counts),
        "profiles": 2,
        "repeats": 2,
        "builds": builds,
        "runs": runs,
        "source_sha256": frozen,
        "original_fixture_pins_unchanged": 145,
        "editor_dependencies_unchanged": 543,
        "editor_rebuilt": False,
        "overflow_count": sum(json.loads(Path(str(Path(r["output"]) ) + ".engine-counts.json").read_text()).get("overflow", 0) for r in runs),
        "limits": [
            "Static prepared BSP props with explicit completed hull-cache manifest; actual benchmark poses and native partition query order.",
            "Only swept nonray queries with mode 0 or 3, null transforms, and supplied world/material/annotation providers.",
            "No original process, native x86 run, editor integration, dynamic geometry, live cache/archive policy, production surface binding, or spawn acceptance.",
        ],
    }
    (run / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": result["status"], "receipt": str(run / "results.json"), "coverage": dict(counts), "build": builds}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    main(parser.parse_args().directory)
