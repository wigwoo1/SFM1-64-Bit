"""Static installed-engine gate for the skill config command path.

This intentionally authenticates code and initialization prerequisites only.
It never maps or calls the original DLLs and never modifies the installation.
"""
import hashlib
import json
import struct
import sys
from pathlib import Path

from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges

GAME = Path(r"F:\SteamLibrary\steamapps\common\SourceFilmmaker\game")
PIN_SERVER = "47a03f6bce8f519dafe1cfbcb9ba97cf0b0069d6eab57c2a52cffd61c66265d4"
PIN_ENGINE = "c084b859142f39e3a1040a550e5e2edf44940f1f5fb9fe46cf257f25bb5b5e4f"


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def references_in_text(image, target):
    rva, size, raw = image.sections[0]
    pattern = struct.pack("<I", target)
    data = image.b[raw:raw + size]
    return [image.base + rva + i for i in range(len(data) - 3)
            if data[i:i + 4] == pattern]


def audit(output):
    output = Path(output).resolve()
    if not str(output).replace("\\", "/").casefold().startswith("d:/sfm64-development-tests/"):
        raise RuntimeError("evidence output must stay under D:\\SFM64-development-tests")
    output.mkdir(parents=True, exist_ok=False)
    server_path = GAME / "tf/bin/server.dll"
    engine_path = GAME / "bin/engine.dll"
    if sha(server_path) != PIN_SERVER or sha(engine_path) != PIN_ENGINE:
        raise RuntimeError("pinned read-only reference DLL changed")
    server, server_spans = verify_installed_ranges(server_path, output / "server.local.txt", [
        ("whole skill config helper", 0x10150790, 0x1015087C),
        ("whole inherited constructor caller", 0x1017AAB0, 0x1017ABB9),
    ])
    engine, engine_spans = verify_installed_ranges(engine_path, output / "engine.local.txt", [
        ("VEngineServer022 registration", 0x1030C010, 0x1030C025),
        ("VEngineServer022 factory", 0x1012A190, 0x1012A196),
        ("server command validation", 0x1012A980, 0x1012A9DD),
        ("queue insertion lock and dispatch", 0x10144440, 0x101444C6),
        ("execute interface trampoline", 0x101E5570, 0x101E5575),
        ("command buffer execution", 0x10144D50, 0x10144F36),
        ("five-buffer constructor loop", 0x1030C900, 0x1030C930),
        ("five-buffer command flags loop", 0x10143DA0, 0x10143DBF),
        ("single command buffer initialization", 0x102608A0, 0x10260945),
        ("queue backing allocator", 0x1025FF50, 0x1025FFE0),
        ("embedded command tokenizer initialization", 0x1024F390, 0x1024F3CA),
        ("command buffer cleanup loop", 0x10316FF0, 0x10317013),
        ("queue-lock zeroing routine", 0x1030C930, 0x1030C93D),
    ])
    vtable = engine.word(0x10402A1C)
    if [engine.word(vtable + x) for x in (8, 0x94, 0x98)] != [0x1012B040, 0x1012A980, 0x101E5570]:
        raise RuntimeError("VEngineServer022 slot targets changed")
    if engine.string(0x1034BB28) != "VEngineServer022":
        raise RuntimeError("interface identity changed")
    base, end, stride = 0x106297B0, 0x10635254, 0x2554
    if end - base != 5 * stride:
        raise RuntimeError("unexpected command buffer count or stride")
    if references_in_text(engine, 0x106297B0).count(0x10143DA2) != 1:
        raise RuntimeError("constructor loop no longer references command-buffer base")
    init_table = [engine.word(p) for p in range(0x1031B300, 0x1031B380, 4)]
    if init_table[15] != 0x1030C900 or init_table[16] != 0x1030C930:
        raise RuntimeError("expected constructor/lock entries missing from engine init table")
    bss_unbacked = []
    for address in (base, end, 0x10635258):
        try:
            engine.offset(address)
        except ValueError:
            bss_unbacked.append(hex(address))
    if len(bss_unbacked) != 3:
        raise RuntimeError("expected zero-initialized command globals are not BSS-backed")
    if sha(server_path) != PIN_SERVER or sha(engine_path) != PIN_ENGINE:
        raise RuntimeError("read-only reference DLL changed during static audit")
    result = {
        "status": "VERIFIED_STATIC_INITIALIZATION_GATE; COMMAND EXECUTION UNVERIFIED",
        "reference_sha256": {"server.dll": PIN_SERVER, "engine.dll": PIN_ENGINE},
        "complete_spans": {"server": server_spans, "engine": engine_spans},
        "interface": {"name": "VEngineServer022", "factory_object": hex(0x10402A1C),
                      "slots": {"get_is_dedicated": "0x1012b040", "enqueue": "0x1012a980",
                                "execute": "0x101e5570"}},
        "command_buffers": {"base": hex(base), "count": 5, "stride": hex(stride),
                             "exclusive_end": hex(end), "bss_unbacked_globals": bss_unbacked,
                             "engine_init_table_entries": [hex(init_table[15]), hex(init_table[16])]},
        "verified_findings": [
            "Helper 0x10150790 and its caller 0x1017aab0 are complete authenticated spans.",
            "Helper's interface slots route to actual validator 0x1012a980 then queue worker 0x10144440, and execution trampoline 0x101e5570 then executor 0x10144d50.",
            "Queue worker locks global 0x10635254/0x10635258 and inserts into one of five command buffers at 0x106297b0 + source*0x2554.",
            "Engine init-table order includes 0x1030c900, which initializes each of the five buffers via 0x102608a0, then 0x1030c930, which zeros queue-lock state.",
            "Per-buffer initialization allocates through the engine allocator-owner interface and initializes embedded command tokenizer state/shared token separators; its global command-buffer storage has no file backing and starts zero-filled in the private mapping.",
        ],
        "runtime_gate": [
            "The prior reference fixture initializes the engine CRT and VEngineCvar007 only; it does not run engine-wide static initialization or the actual command-buffer initializer table.",
            "No command enqueue, Cbuf_Execute call, exec command registration, disposable config lookup, or command execution was attempted.",
            "Static evidence alone is not proof of runtime validity. See the separate command-buffer lifecycle verifier for bounded isolated initializer/cleanup evidence; executor validity and config isolation remain separate requirements.",
        ],
        "non_actions": ["no original DLL code execution", "no SFM launch or UI control", "no original file writes", "no editor rebuild"],
    }
    path = output / "results.json"
    path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    result["receipt_sha256"] = sha(path)
    print(json.dumps({"receipt": str(path), "receipt_sha256": result["receipt_sha256"],
                      "status": result["status"], "engine_spans": len(engine_spans),
                      "server_spans": len(server_spans)}, indent=2))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python work/audit_skill_config_command_pipeline.py <fresh D: output directory>")
    audit(sys.argv[1])
