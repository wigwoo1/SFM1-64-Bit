"""Expand the accepted normal-limit comparison across startup profiles 0 and 1.

This is test-only coverage. It does not change either native candidate or editor.
"""
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

import verify_whole_map_whitelist_reference as v
from audit_game_service_player_limits import ROOT, TEST, sha, SERVER
from verify_composed_base_voice import verify_pe
from verify_whitelist_path_id_enumeration import cleanup_registry
from audit_map_whitelist_composition import check_registry_absent

PRIMARY = TEST / '20261203-derived-normal2/verify-750fmy5p/results.json'
PRIMARY_SHA256 = '6623bda3af93d8d81f9c6b28e49bbeecc1e902264169c6d6f127b2d52b93c9ee'
SUPPLEMENT = TEST / '20261203-derived-normal-finalize1/verification-supplement.local.json'
SUPPLEMENT_SHA256 = '5effd95dc16e0390bcec7e40ffe685f1716ae86a25e1999dce8684d5fa44f544'
FROZEN_FILES = (
    'derived_normal_player_limit_reference_fixture.h',
    'probe_derived_normal_player_limit_reference.cpp',
    'build_derived_normal_player_limit_reference.cmd',
    'verify_derived_normal_player_limit_reference.py',
    'source_derived_normal_player_limits_candidate.h',
    'probe_derived_normal_player_limit_native.cpp',
)
DUMPBIN = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')
FORBIDDEN_DLLS = ('engine.dll', 'tier0.dll', 'vstdlib.dll', 'server.dll')


def hash_file(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def add_guard(guard, path, expected_hash=None):
    path = str(Path(path).resolve())
    digest = hash_file(path)
    if expected_hash is not None:
        assert digest == expected_hash, (path, digest, expected_hash)
    if path in guard:
        assert guard[path] == digest, (path, guard[path], digest)
    guard[path] = digest


def verify_supplement_artifacts(guard, supplement):
    assert supplement['status'] == 'VERIFIED_BOUNDED_DERIVED_NORMAL_LIMITS_SUPPLEMENT'
    assert supplement['primary_receipt'] == str(PRIMARY)
    assert supplement['primary_sha256'] == PRIMARY_SHA256
    assert supplement['guarded_inputs_unchanged'] == 8311
    assert supplement['editor_dependencies_unchanged'] == 543
    for run in supplement['runs']:
        for native in run['natives']:
            add_guard(guard, native['path'], native['sha256'])
            add_guard(guard, native['events'], native['events_sha256'])


def verify_imports(exe, arch):
    output = subprocess.run(
        [str(DUMPBIN), '/nologo', '/imports', str(exe)],
        capture_output=True, text=True, timeout=60, check=True,
    ).stdout
    dlls = [name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$', output, re.M | re.I)]
    wanted = ['kernel32.dll'] if arch == 'x64' else ['advapi32.dll', 'kernel32.dll']
    assert dlls == wanted, (arch, dlls)
    if arch == 'x64':
        raw = Path(exe).read_bytes().lower()
        assert all(name.encode('ascii') not in raw for name in FORBIDDEN_DLLS), FORBIDDEN_DLLS
    return dlls


def main(directory):
    directory = Path(directory).resolve()
    assert directory.is_relative_to(TEST.resolve()), directory
    directory.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix='verify-', dir=directory))
    print(run, flush=True)

    assert hash_file(PRIMARY) == PRIMARY_SHA256
    assert hash_file(SUPPLEMENT) == SUPPLEMENT_SHA256
    prior = json.loads(PRIMARY.read_text())
    supplement = json.loads(SUPPLEMENT.read_text())
    assert prior['status'] == 'VERIFIED_BOUNDED_ORIGINAL_NORMAL_PLAYER_LIMIT_VALUES_AND_CALLBACK_EFFECTS'
    assert len(prior['guarded_inputs']) == 8311
    assert prior['cases'] == 17 and prior['editor_dependencies_unchanged'] == 543
    guard = dict(prior['guarded_inputs'])
    add_guard(guard, PRIMARY, PRIMARY_SHA256)
    add_guard(guard, SUPPLEMENT, SUPPLEMENT_SHA256)
    for build in prior['builds'].values():
        add_guard(guard, build['executable'], build['sha256'])
    for sample in prior['runs']:
        for key in ('report', 'reference', 'events'):
            hash_key = {'report': 'report_sha256', 'reference': 'reference_sha256', 'events': 'events_sha256'}[key]
            add_guard(guard, sample[key], sample[hash_key])
        for native in sample['natives']:
            add_guard(guard, native['path'], native['sha256'])
    verify_supplement_artifacts(guard, supplement)
    for name in FROZEN_FILES:
        add_guard(guard, ROOT / 'work' / name)
    add_guard(guard, __file__)
    for path, expected_hash in guard.items():
        assert hash_file(path) == expected_hash, path

    providers = run / 'providers'
    providers.mkdir()
    provider_source = TEST / '20261203-path-id-crc1/verify-zsf66ybc/providers'
    for source in [*provider_source.glob('*.dll'), SERVER]:
        target = providers / source.name
        shutil.copyfile(source, target)
        add_guard(guard, target, hash_file(source))

    build = subprocess.run(
        ['cmd', '/c', str(ROOT / 'work/build_derived_normal_player_limit_reference.cmd'), str(run)],
        cwd=ROOT, capture_output=True, text=True, timeout=300,
    )
    (run / 'build-console.local.txt').write_text(build.stdout + build.stderr)
    assert build.returncode == 0, (build.returncode, build.stdout, build.stderr)
    builds = {}
    specs = (
        ('x86', 'derived_normal_player_limit_reference_x86.exe', 'build.log', 0x14C, 0x10B),
        ('x64', 'normal_player_limit_native_x64.exe', 'native-build.log', 0x8664, 0x20B),
    )
    for arch, name, log_name, machine, magic in specs:
        log = (run / log_name).read_text()
        assert not re.search(r'\b(?:warning|error)\b', log, re.I), (arch, log)
        exe = run / name
        digest = verify_pe(exe, machine, magic)
        imports = verify_imports(exe, arch)
        builds[arch] = {
            'executable': str(exe), 'sha256': digest, 'warnings': 0,
            'machine': 'AMD64' if arch == 'x64' else 'x86',
            'pe_magic': 'PE32+' if arch == 'x64' else 'PE32',
            'direct_imports': imports,
        }

    execution = json.loads((TEST / '20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text())
    cases = [(tv, n) for tv in (0, 1) for n in (-1, 0, 1, 2, 24, 32, 64, 2147483647)] + [(0, 32)]
    expected = struct.pack('<I', 17)
    native_input = struct.pack('<I', 17)
    expected_effects = struct.pack('<I', 17)
    for index, (tv, n) in enumerate(cases):
        argument = ((n + tv + 2**31) % 2**32) - 2**31
        upper = 32 + tv if argument < 1 else max(2, min(argument, 32))
        chosen = max(2, min(24 if argument < 1 else argument, upper))
        expected += struct.pack('<4i', 0, 2, upper, chosen)
        native_input += struct.pack('<9i', 1, 2, 32, 24, n, tv, 0, 0, 0)
        repeats = 2 if tv else 1
        expected_effects += struct.pack('<5I', index, 1, repeats, repeats, repeats)
        message = ('maxplayers set to %i (extra slot was added for SourceTV)\n'
                   if tv else 'maxplayers set to %i\n')
        expected_effects += (v.text(message) + struct.pack('<i', chosen)) * repeats
    expected_file = run / 'expected.bin'
    effects_file = run / 'expected-effects.bin'
    native_input_file = run / 'native-input.bin'
    expected_file.write_bytes(expected)
    effects_file.write_bytes(expected_effects)
    native_input_file.write_bytes(native_input)
    for path in (expected_file, effects_file, native_input_file):
        add_guard(guard, path)

    runs = []
    for profile in (0, 1):
        for repeat in range(2):
            current = run / f'profile{profile}_repeat{repeat}'
            current.mkdir()
            fixture_root = current / 'fixtures'
            expected_tree, parser, source_info, game = v.fixtures(fixture_root, profile)
            parser_file = current / 'parser.bin'
            unused_file = current / 'unused.bin'
            parser_file.write_bytes(parser)
            unused_file.write_bytes(b'')
            env = {'SystemRoot': os.environ['SystemRoot'], 'TEMP': str(current), 'TMP': str(current)}
            env_file = current / 'env.bin'
            entries = [key + '=' + value for key, value in env.items()]
            env_file.write_bytes(v.u(len(entries)) + b''.join(v.text(entry) for entry in entries))
            report = current / 'actual.local.json'
            args = list(execution['args'])
            args[0] = builds['x86']['executable']
            args[1:5] = [str(providers / 'engine.dll'), str(providers), str(report), str(fixture_root)]
            args[6:8] = [str(parser_file), str(env_file)]
            args[8] = str(profile)
            args[10] = str(unused_file)
            try:
                original = subprocess.run(
                    args, cwd=current, env=env, capture_output=True, text=True,
                    timeout=120, creationflags=0x08000000,
                )
            finally:
                cleanup_registry(report)
            (current / 'stdout.local.txt').write_text(original.stdout)
            (current / 'stderr.local.txt').write_text(original.stderr)
            (current / 'execution.local.json').write_text(
                json.dumps({'args': args, 'returncode': original.returncode}, indent=2) + '\n'
            )
            assert original.returncode == 0, (profile, repeat, original.returncode, original.stdout, original.stderr[-3500:])
            report_data = json.loads(report.read_text())
            assert report_data['full_private_image_predicted']
            assert report_data['private_image_unmapped'] and report_data['registry_retired']
            check_registry_absent(report)
            assert v.file_tree(fixture_root) == expected_tree
            wire = Path(str(report) + '.wire.bin')
            v.check_wire(wire, fixture_root, profile, current, source_info, game)
            reference = Path(str(report) + '.normal.bin')
            events = Path(str(reference) + '.events')
            assert reference.read_bytes() == expected, (profile, repeat, 'original normal-limit mismatch', reference)
            assert events.read_bytes() == expected_effects, (profile, repeat, 'original callback/effect mismatch', events)

            native_runs = []
            for native_repeat in range(2):
                output = current / f'native{native_repeat}.bin'
                native = subprocess.run(
                    [builds['x64']['executable'], str(native_input_file), str(output)],
                    capture_output=True, text=True, timeout=45,
                )
                (current / f'native{native_repeat}.local.txt').write_text(native.stdout + native.stderr)
                assert native.returncode == 0, (profile, repeat, native_repeat, native.returncode, native.stdout, native.stderr)
                native_bytes = output.read_bytes()
                native_event_path = Path(str(output) + '.events')
                native_event_bytes = native_event_path.read_bytes()
                assert native_bytes == expected == reference.read_bytes(), (profile, repeat, native_repeat, 'native limits differ')
                assert native_event_bytes == expected_effects == events.read_bytes(), (profile, repeat, native_repeat, 'native effects differ')
                native_runs.append({
                    'path': str(output), 'sha256': sha(output),
                    'events': str(native_event_path), 'events_sha256': sha(native_event_path),
                })
            runs.append({
                'profile': profile, 'repeat': repeat,
                'profile_name': 'singleplayer_only_tracking_disabled' if profile == 0 else 'multiplayer_only_tracking_enabled',
                'report': str(report), 'report_sha256': sha(report),
                'fixture_root': str(fixture_root),
                'parser_input': str(parser_file), 'parser_input_sha256': sha(parser_file),
                'environment_input': str(env_file), 'environment_input_sha256': sha(env_file),
                'expected_tree_entries': len(expected_tree),
                'wire': str(wire), 'wire_sha256': sha(wire),
                'reference': str(reference), 'reference_sha256': sha(reference),
                'events': str(events), 'events_sha256': sha(events),
                'native_runs': native_runs,
            })
            print(f'PASS profile{profile} repeat{repeat}: original startup and normal initializer; two native comparisons', flush=True)

    assert len(runs) == 4 and sum(len(sample['native_runs']) for sample in runs) == 8
    for path, digest in guard.items():
        assert hash_file(path) == digest, path
    dependencies = json.loads((ROOT / 'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(dependencies) == 543
    for relative, digest in dependencies.items():
        assert sha(ROOT / relative) == digest, relative

    result = {
        'status': 'VERIFIED_BOUNDED_DERIVED_NORMAL_LIMITS_PROFILES_0_AND_1',
        'verified_utc': datetime.now(timezone.utc).isoformat(),
        'primary_receipt': str(PRIMARY), 'primary_sha256': PRIMARY_SHA256,
        'supplement': str(SUPPLEMENT), 'supplement_sha256': SUPPLEMENT_SHA256,
        'guarded_inputs': guard, 'builds': builds, 'runs': runs,
        'profiles': [0, 1], 'original_runs': 4, 'native_runs': 8,
        'states_per_run': 17, 'original_normal_initializations_per_run': 25,
        'derived_setter_diagnostics_per_run': 25, 'sourcetv_callbacks_per_run': 17,
        'editor_dependencies_unchanged': 543, 'editor_rebuilt': False,
        'limitations': [
            'Profile 0 exercises the real singleplayer_only startup with tracking disabled; the normal initializer does not invoke whitelist CRC caching. This does not repair the separate disabled-tracking CRC failure.',
            'The two profiles use genuine mod context and TF2 provider values. This is not every provider absence/invalid service or general ConVar registry behavior.',
            'Native reproduces the admitted synchronous normal-limit values and callback/diagnostic effects using borrowed typed controls; no full editor, whole-map, rendering, or SFM GUI workflow was tested.',
            'The comparison preserves the accepted late reference-control admission model and does not establish production global-constructor scheduling.',
        ],
    }
    receipt = run / 'results.json'
    receipt.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({
        'receipt': str(receipt), 'sha256': sha(receipt),
        'builds': builds, 'protected_inputs': len(guard),
        'original_runs': len(runs), 'native_runs': sum(len(sample['native_runs']) for sample in runs),
    }, indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
