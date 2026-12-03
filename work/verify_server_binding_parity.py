"""Compare the unchanged native binding algorithm with two fresh original runs.

Native providers here are borrowed-address identity fixtures only. This is not a
Source service implementation or an editor/runtime compatibility test.
"""
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

import audit_map_plugin_owner_prerequisites as guards
from verify_native_fps_value_parity import DUMPBIN, sha, verify_pe

ROOT = Path(__file__).resolve().parents[1]
TEST = Path(r"D:\SFM64-development-tests")
ORIGINAL = ROOT / "work/verify_server_service_binding_reference.py"
CANDIDATE = ROOT / "work/source_interface_bindings_candidate.h"
PINNED_CANDIDATE = "f25c4bbc92b14166466b9793570125b6b6f04e5c8f9e9a880da9df636ef4585a"
PINNED_ORIGINAL = "364d03d2f6a96d0d4bc1371f6e71a7e3669b0175dc5b56d3face6e16ba9a1d7a"
EDITOR_STATUS = ROOT / "publication/stage/docs/build-status.json"
PYTHON = Path(sys.executable)
BUILD = ROOT / "work/build_server_binding_parity_x64.cmd"
NATIVE_SOURCE = ROOT / "work/probe_server_binding_parity_native.cpp"


def text(value):
    raw = value.encode("ascii")
    return struct.pack("<I", len(raw)) + raw


class Reader:
    def __init__(self, data):
        self.data = data
        self.at = 0

    def take(self, count):
        end = self.at + count
        assert end <= len(self.data), "truncated binary test record"
        value = self.data[self.at:end]
        self.at = end
        return value

    def u32(self):
        return struct.unpack("<I", self.take(4))[0]

    def i32(self):
        return struct.unpack("<i", self.take(4))[0]

    def u64(self):
        return struct.unpack("<Q", self.take(8))[0]

    def string(self):
        return self.take(self.u32()).decode("ascii")


def canonical(states):
    output = bytearray(struct.pack("<I", len(states)))
    for state in states:
        output += struct.pack("<3I", state["stage"], state["depth"], len(state["history"]))
        output += struct.pack("<56I", *state["presence"])
        for index, phase in state["history"]:
            output += struct.pack("<Ii", index, phase)
    return bytes(output)


def predicted_states(availability):
    presence = [int(row["present"]) for row in availability]
    assert len(presence) == 56 and sum(presence) == 29
    history = [(index, 0) for index, value in enumerate(presence) if value]
    return [
        {"stage": 0, "depth": 0, "presence": [0] * 56, "history": []},
        {"stage": 1, "depth": 1, "presence": presence, "history": history},
        {"stage": 2, "depth": 0, "presence": [0] * 56, "history": history},
    ]


def parse_original_binding(path, alias_rvas, expected_states):
    reader = Reader(Path(path).read_bytes())
    assert reader.u32() == 3
    by_rva = {rva: index for index, rva in enumerate(alias_rvas)}
    states = []
    for expected in expected_states:
        stage, depth, count = reader.u32(), reader.u32(), reader.u32()
        presence = [reader.u32() for _ in range(56)]
        history = []
        for _ in range(count):
            rva, phase = reader.u32(), reader.i32()
            assert rva in by_rva, "original history RVA is not an oracle alias cell"
            history.append((by_rva[rva], phase))
        state = {"stage": stage, "depth": depth, "presence": presence, "history": history}
        assert state == expected, (path, state, expected)
        states.append(state)
    tail = [reader.u32() for _ in range(4)]
    assert tail == [1, 1, 1, 56], "original trampoline/worker/disconnect/query counts"
    assert reader.at == len(reader.data)
    return canonical(states), tail


def parse_native(path, names, availability):
    reader = Reader(Path(path).read_bytes())
    assert reader.u32() == 0x31525042  # BPR1
    assert reader.u32() == 1, "one factory"
    cells_pointer = reader.u64()
    assert cells_pointer > 0xFFFFFFFF, "native cells pointer was truncated to x86"
    count = reader.u32()
    assert count == 3
    states = []
    for _ in range(count):
        stage, depth, history_count = reader.u32(), reader.i32(), reader.u32()
        presence = [reader.u32() for _ in range(56)]
        history = [(reader.u32(), reader.i32()) for _ in range(history_count)]
        states.append({"stage": stage, "depth": depth, "presence": presence, "history": history})
    calls_count = reader.u32()
    assert calls_count == 56
    identities_by_name = {}
    for index in range(calls_count):
        call_index, provider_index, pointer = reader.u32(), reader.u32(), reader.u64()
        name = reader.string()
        row = availability[index]
        assert call_index == index and name == names[index] == row["name"]
        if row["present"]:
            assert provider_index == row["provider_index"] and pointer > 0xFFFFFFFF
            prior = identities_by_name.setdefault(name, pointer)
            assert prior == pointer, "duplicate service names must share identity"
        else:
            assert provider_index == 0xFFFFFFFF and pointer == 0
    assert reader.at == len(reader.data)
    return canonical(states), cells_pointer


def main(parent_arg):
    parent = Path(parent_arg).resolve()
    assert parent.is_relative_to(TEST.resolve()), "private test output must stay under D: test root"
    assert not parent.exists(), "choose a new unused test directory"
    assert sha(CANDIDATE) == PINNED_CANDIDATE
    assert sha(ORIGINAL) == PINNED_ORIGINAL

    prior_path = TEST / "20261203-server-binding1/verify-n8bm39ti/results.json"
    prior = json.loads(prior_path.read_text())
    assert prior["status"] == "VERIFIED_ORIGINAL_SERVER_SERVICE_BINDING_HISTORY_AND_RETIREMENT"
    assert prior["protected_count"] == 8716 and prior["editor_dependencies_unchanged"] == 543
    guards.verify_guards(prior["guarded_inputs"])
    deps = json.loads(EDITOR_STATUS.read_text())["editor_source_dependencies"]
    assert len(deps) == 543
    for relative, wanted in deps.items():
        assert sha(ROOT / relative) == wanted, relative

    parent.mkdir(parents=True)
    out = parent / "parity"
    out.mkdir()
    original_root = out / "fresh-original"
    original = subprocess.run(
        [str(PYTHON), str(ORIGINAL), str(original_root)], cwd=ROOT,
        capture_output=True, text=True, timeout=1200,
    )
    (out / "original-verifier.stdout.txt").write_text(original.stdout)
    (out / "original-verifier.stderr.txt").write_text(original.stderr)
    assert original.returncode == 0, (original.returncode, original.stdout, original.stderr[-6000:])
    match = re.search(r'"receipt":\s*"([^"]+)"', original.stdout)
    assert match, original.stdout[-2000:]
    receipt_path = Path(match.group(1))
    result = json.loads(receipt_path.read_text())
    assert result["status"] == "VERIFIED_ORIGINAL_SERVER_SERVICE_BINDING_HISTORY_AND_RETIREMENT"
    assert result["original_runs"] == 2 and len(result["runs"]) == 2
    assert result["protected_count"] == 8716 and result["editor_dependencies_unchanged"] == 543
    assert result["editor_rebuilt"] is False
    assert len(result["binding_alias_cells"]) == 56
    assert len(set(result["binding_alias_cells"])) == 56
    assert result["runs"][0]["availability"] == result["runs"][1]["availability"]
    availability = result["runs"][0]["availability"][:56]
    names = result["query_names"][:56]
    assert len(names) == len(availability) == 56
    assert [row["name"] for row in availability] == names
    expected_states = predicted_states(availability)
    expected_wire = canonical(expected_states)
    expected_path = out / "independent-expected-state.bin"
    expected_path.write_bytes(expected_wire)

    original_canonicals = []
    original_tails = []
    for run in result["runs"]:
        binding = Path(run["binding_wire"])
        assert sha(binding) == run["binding_sha256"]
        state_wire, tail = parse_original_binding(binding, result["binding_alias_cells"], expected_states)
        assert state_wire == expected_wire
        original_canonicals.append(state_wire)
        original_tails.append(tail)
    assert original_canonicals[0] == original_canonicals[1] == expected_wire

    corpus = bytearray(struct.pack("<I", 56))
    for name, row in zip(names, availability):
        corpus += text(name)
        corpus += struct.pack("<2I", int(row["present"]),
                              row["provider_index"] if row["present"] else 0xFFFFFFFF)
    corpus_path = out / "owned-provider-identity-fixtures.bin"
    corpus_path.write_bytes(corpus)

    build_dir = out / "native-x64-build"
    build = subprocess.run(
        ["cmd", "/c", str(BUILD), str(build_dir)], cwd=ROOT,
        capture_output=True, text=True, timeout=300,
    )
    (out / "native-build-console.txt").write_text(build.stdout + build.stderr)
    assert build.returncode == 0, (build.returncode, build.stdout, build.stderr[-6000:])
    build_log = build_dir / "native-build.log"
    build_text = build_log.read_text(errors="replace")
    assert not re.search(r"\b(?:warning|error)\b", build_text, re.I), build_text
    exe = build_dir / "server_binding_parity_native_x64.exe"
    digest = verify_pe(exe, 0x8664, 0x20B)
    imports = subprocess.run([str(DUMPBIN), "/nologo", "/imports", str(exe)],
                             capture_output=True, text=True, check=True).stdout
    (out / "native-imports.txt").write_text(imports)
    dlls = sorted({name.lower() for name in re.findall(r"^\s+([\w.-]+\.dll)\s*$", imports, re.M | re.I)})
    assert all("server" not in name and "engine" not in name and "filesystem" not in name for name in dlls), dlls
    assert not any(word in imports.lower() for word in ("server.dll", "engine.dll", "filesystem_stdio.dll"))

    native_execs = []
    for original_index, run in enumerate(result["runs"]):
        for repeat in range(2):
            output_path = out / f"native-run-{original_index}-{repeat}.bin"
            execution = subprocess.run([str(exe), str(corpus_path), str(output_path)],
                                       cwd=out, capture_output=True, text=True, timeout=30)
            native_execs.append(dict(original_run=original_index, repeat=repeat,
                                     returncode=execution.returncode, stdout=execution.stdout.strip(),
                                     stderr=execution.stderr.strip(), output=str(output_path)))
            assert execution.returncode == 0, native_execs[-1]
            native_wire, _ = parse_native(output_path, names, availability)
            assert native_wire == expected_wire == original_canonicals[original_index]
    assert len(native_execs) == 4

    # Recheck the frozen inherited set and project-wide editor dependency closure.
    guards.verify_guards(prior["guarded_inputs"])
    for relative, wanted in deps.items():
        assert sha(ROOT / relative) == wanted, relative
    assert sha(CANDIDATE) == PINNED_CANDIDATE and sha(ORIGINAL) == PINNED_ORIGINAL

    report = {
        "status": "VERIFIED_NATIVE_X64_SERVER_BINDING_ALGORITHM_PARITY",
        "verified_utc": datetime.now(timezone.utc).isoformat(),
        "scope": "one factory, initial empty history, 56 ordered aliases, one balanced disconnect; identity fixtures only",
        "native": {"executable": str(exe), "sha256": digest, "machine": "AMD64 PE32+",
                   "warnings": 0, "imports": dlls, "executions": native_execs},
        "original_reference": {"receipt": str(receipt_path), "sha256": sha(receipt_path),
                               "build": result["build"], "runs": [r["binding_wire"] for r in result["runs"]],
                               "separately_checked_trampoline_worker_disconnect_query_counts": original_tails},
        "rows": 56, "present_provider_rows": 29, "native_factory_count": 1,
        "native_factory_queries_per_execution": 56,
        "independent_expected_sha256": sha(expected_path),
        "candidate_sha256_unchanged": PINNED_CANDIDATE,
        "protected_prior_inputs_rechecked": len(prior["guarded_inputs"]),
        "editor_dependencies_rechecked": len(deps), "editor_rebuilt": False,
        "limitations": [
            "Provider objects are test-only borrowed identity fixtures and do not implement Source service APIs.",
            "Original behavioral evidence is 32-bit; this verifies parity of one unchanged bookkeeping algorithm, not the native editor, engine, providers, initialization, or game workflow.",
            "Only one factory from zero history and one balanced disconnect were compared; repeat connection, rebinding, populated fallback slots, application startup and SFM rendering remain unverified.",
        ],
    }
    result_path = out / "results.json"
    result_path.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"receipt": str(result_path), "sha256": sha(result_path),
                      "native_executable": str(exe), "native_sha256": digest,
                      "original_runs": 2, "native_runs": 4, "protected": len(prior["guarded_inputs"]),
                      "editor_dependencies": len(deps)}, indent=2))


if __name__ == "__main__":
    assert len(sys.argv) == 2
    main(sys.argv[1])
