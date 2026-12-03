"""Actual helper factory/leaf/module lifetime plus static binding prerequisites.

Original x86 reference only. This does not invoke the plugin loader or map.
"""
import json
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from audit_game_service_player_limits import ENGINE, ROOT, SERVER, TEST, sha, import_at
from audit_map_plugin_owner_prerequisites import verify_guards
from verify_sliding_door_spawn import verify_installed_ranges
from verify_native_fps_value_parity import DUMPBIN, include_closure, verify_pe

PARENT = TEST / '20261203-borrowed-fps-value1/verify-8uyqd94t/results.json'
PIN = '01921d7eef23c32ab3bbc6132ea0aec3cd12c0545e7335b6992fa0ad9a954c48'
FILES = ('probe_plugin_helper_provider_reference.cpp',
         'build_plugin_helper_provider_reference.cmd', 'verify_plugin_helper_provider_reference.py')


def main(directory):
    directory = Path(directory).resolve()
    assert directory.is_relative_to(TEST.resolve())
    directory.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix='verify-', dir=directory))
    print(out, flush=True)
    assert sha(PARENT) == PIN
    prior = json.loads(PARENT.read_text())
    guard = dict(prior['guarded_inputs'])
    assert len(guard) == 8476
    guard[str(PARENT)] = PIN
    for name in FILES:
        include_closure(ROOT / 'work' / name, guard)
    verify_guards(guard)
    server, sr = verify_installed_ranges(SERVER, out / 'helper-leaf.local.txt', [
        ('whole helper interface registration', 0x10420f50, 0x10420f65),
        ('whole helper singleton factory', 0x101d8200, 0x101d8206),
        ('whole helper method', 0x1023de60, 0x1023de65)])
    assert [row['instruction'] for row in sr[-1]['instructions']] == ['mov         al,1', 'ret         10h']
    assert server.string(0x104bec04) == 'PluginHelpersCheck001'
    assert server.word(0x105c9754) == 0x104bec00 and server.word(0x104bec00) == 0x1023de60
    engine, er = verify_installed_ranges(ENGINE, out / 'engine-factories.local.txt', [
        ('whole engine Connect', 0x101cdfc0, 0x101ce0f7),
        ('whole engine Disconnect', 0x101ce100, 0x101ce13c),
        ('whole game module acquisition', 0x101caca0, 0x101caee2),
        ('whole game module unload', 0x101cb4a0, 0x101cb4d5),
        ('whole module factory resolver', 0x102521a0, 0x102521ba),
        ('whole actual plugin helper consumer', 0x10122b60, 0x10122c6f)])
    ins = {row['address']: row['instruction'] for span in er for row in span['instructions']}
    for address, text in {
        0x101cdfc7: 'mov         esi,dword ptr [ebp+8]',
        0x101cdfd0: 'mov         dword ptr ds:[1066CA74h],esi',
        0x101ce134: 'mov         dword ptr ds:[1066CA74h],esi',
        0x101cae98: 'mov         dword ptr ds:[1066CA80h],ecx',
        0x101cb4b5: 'mov         dword ptr ds:[1066CA80h],esi',
        0x10122bc1: 'cmp         dword ptr [esi+18h],0',
        0x10122bda: 'mov         ecx,dword ptr [esi+18h]',
        0x10122be0: 'call        edx',
    }.items():
        assert ins[address] == text, (hex(address), ins.get(address), text)
    imports = {hex(slot): import_at(engine, slot) for slot in (0x1031a228, 0x1031a22c)}
    assert imports['0x1031a228'][1] == 'GetProcAddress'
    assert imports['0x1031a22c'][1] == 'FreeLibrary'

    providers = out / 'providers'
    providers.mkdir()
    source = TEST / '20261203-path-id-crc1/verify-zsf66ybc/providers'
    for path in [SERVER, *(source / name for name in ('tier0.dll', 'vstdlib.dll', 'steam_api.dll'))]:
        destination = providers / path.name
        shutil.copyfile(path, destination)
        guard[str(destination)] = sha(path)
    build = subprocess.run(['cmd', '/c', str(ROOT / 'work/build_plugin_helper_provider_reference.cmd'), str(out)],
                           cwd=ROOT, capture_output=True, text=True, timeout=180)
    (out / 'build-console.local.txt').write_text(build.stdout + build.stderr)
    assert build.returncode == 0, (build.returncode, build.stdout, build.stderr)
    content = (out / 'build.log').read_text()
    assert not re.search(r'\b(?:warning|error)\b', content, re.I), content
    exe = out / 'plugin_helper_provider_reference_x86.exe'
    digest = verify_pe(exe, 0x14c, 0x10b)
    inspection = subprocess.run([str(DUMPBIN), '/nologo', '/imports', str(exe)],
                                capture_output=True, text=True, check=True, timeout=30).stdout
    (out / 'imports.local.txt').write_text(inspection)
    imported_dlls = sorted({name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$', inspection, re.M | re.I)})
    assert imported_dlls == ['kernel32.dll'], imported_dlls
    guard[str(exe)] = digest
    expected = struct.pack('<I', 16) + b''.join(struct.pack('<4I', i, 0, 1, 1) for i in range(16)) + struct.pack('<I', 1)
    expected_path = out / 'expected.bin'
    expected_path.write_bytes(expected)
    guard[str(expected_path)] = sha(expected_path)
    runs = []
    for repeat in range(2):
        wire = out / f'actual{repeat}.bin'
        actual = subprocess.run([str(exe), str(providers), str(wire)], cwd=out,
                                capture_output=True, text=True, timeout=60, creationflags=0x08000000)
        report = out / f'execution{repeat}.local.json'
        report.write_text(json.dumps(dict(args=actual.args, returncode=actual.returncode,
                                         stdout=actual.stdout, stderr=actual.stderr), indent=2) + '\n')
        assert actual.returncode == 0, (repeat, actual.returncode, actual.stdout, actual.stderr)
        assert wire.read_bytes() == expected, repeat
        guard[str(wire)] = sha(wire)
        guard[str(report)] = sha(report)
        runs.append(dict(wire=str(wire), sha256=sha(wire), execution=str(report), execution_sha256=sha(report)))
        print('PASS actual helper factory/leaf16cases and module retirement', repeat, flush=True)
    for evidence in ('helper-leaf.local.txt', 'engine-factories.local.txt', 'build.log', 'imports.local.txt'):
        path = out / evidence
        guard[str(path)] = sha(path)
    verify_guards(guard)
    deps = json.loads((ROOT / 'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps) == 543
    for path, wanted in deps.items():
        assert sha(ROOT / path) == wanted, path
    result = dict(status='VERIFIED_ORIGINAL_PLUGIN_HELPER_FACTORY_LEAF_AND_MODULE_LIFETIME',
                  verified_utc=datetime.now(timezone.utc).isoformat(), parent_receipt=str(PARENT), parent_sha256=PIN,
                  guarded_inputs=guard, protected_count=len(guard), server_ranges=sr, engine_ranges=er, imports=imports,
                  build=dict(executable=str(exe), sha256=digest, warnings=0, machine='x86/PE32', direct_imports=imported_dlls),
                  expected=str(expected_path), expected_sha256=sha(expected_path), runs=runs, repeats=2,
                  factory_queries_per_run=16, leaf_calls_per_run=16, editor_dependencies_unchanged=543, editor_rebuilt=False,
                  verified=['Actual copied server factory status0 and exact helper singleton/vtable/method identities, within real provider module lifetime.',
                            'Whole two-instruction leaf returns true and ignores four stack words.16opaque null/owned-address masks per child preserve all selected guarded caller cells and singleton vptr. This does not name or model full semantic entity types.',
                            'Real server executable sections preserved; server absent before load and after normal FreeLibrary. Foundational code checked before its retirement. Not a complete provider heap snapshot.',
                            'Whole engine Connect publishes its actual input factory to1066CA74; whole Disconnect clears it. Whole game acquisition publishes successfully loaded module to1066CA80; whole unload clears module/aliases. Static local lifetime proof only; no full game startup/Init/Shutdown run.'],
                  limitations=['Original x86 reference only. No new native service, plugin loader, third-party plugin, complete game initialization, map or editor runtime invocation.',
                               'Engine1066CA74 also has other lifecycle contexts; the authenticated Connect/Disconnect path does not prove all global writes or whole application scheduling.',
                               'Disabled-tracking CRC failure remains unresolved. All old pass/failure receipts and copied provider identities preserved.'])
    receipt = out / 'results.json'
    receipt.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(receipt=str(receipt), sha256=sha(receipt), build=result['build'],
                          repeats=2, factory_queries=32, leaf_calls=32, protected_count=len(guard), editor_dependencies=543), indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
