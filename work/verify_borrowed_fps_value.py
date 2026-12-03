"""Fresh original reference versus one borrowed native owner, two by two repeats."""
import json
import os
import re
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from audit_map_plugin_owner_prerequisites import ROOT, TEST, sha, verify_guards
from verify_native_fps_value_parity import DUMPBIN, expected_wire, include_closure, verify_pe

PARENT = TEST / '20261203-map-plugin-owner1/audit-js_b6wby/results.json'
PIN = 'ab2a5363451bd406de1ef31188c86540c058fe32ed091c1f0dde38baaff12950'
SOURCES = ('source_borrowed_fps_value_candidate.h', 'probe_borrowed_fps_value.cpp',
           'build_borrowed_fps_value_x64.cmd', 'verify_borrowed_fps_value.py')


def inspect_imports(exe, target, expected):
    run = subprocess.run([str(DUMPBIN), '/nologo', '/imports', str(exe)],
                         capture_output=True, text=True, check=True, timeout=30)
    target.write_text(run.stdout)
    names = sorted({value.lower() for value in re.findall(r'^\s+([\w.-]+\.dll)\s*$', run.stdout, re.I | re.M)})
    assert names == sorted(expected), names
    return names


def main(directory):
    directory = Path(directory).resolve()
    assert directory.is_relative_to(TEST.resolve())
    directory.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix='verify-', dir=directory))
    print(out, flush=True)
    assert sha(PARENT) == PIN
    prior = json.loads(PARENT.read_text())
    assert prior['status'] == 'VERIFIED_STATIC_MAP_PLUGIN_OWNER_PREREQUISITES'
    guard = dict(prior['guarded_inputs'])
    assert len(guard) == 8446
    guard[str(PARENT)] = PIN
    for name in SOURCES:
        include_closure(ROOT / 'work' / name, guard)
    verify_guards(guard)

    # The unchanged reference verifier enforces the actual complete enabled
    # startup, mounted-directory oracle, five fps states, registration/removal,
    # full retired-image prediction, private unmap and registry retirement.
    reference_parent = out / 'original'
    reference_parent.mkdir()
    execution = subprocess.run([sys.executable, str(ROOT / 'work/verify_fps_map_reference.py'), str(reference_parent)],
                               cwd=ROOT, capture_output=True, text=True, timeout=600)
    console = out / 'reference-verifier.local.txt'
    console.write_text(execution.stdout + execution.stderr)
    assert execution.returncode == 0, (execution.returncode, execution.stdout[-3000:], execution.stderr[-3000:])
    paths = list(reference_parent.glob('verify-*/results.json'))
    assert len(paths) == 1
    reference_receipt = paths[0]
    reference = json.loads(reference_receipt.read_text())
    assert reference['status'] == 'VERIFIED_ORIGINAL_REGISTERED_FPS_LIFECYCLE'
    assert reference['original_runs'] == 2 and len(reference['runs']) == 2
    guard[str(reference_receipt)] = sha(reference_receipt)
    reference_exe = Path(reference['builds']['x86']['executable'])
    reference_sha = verify_pe(reference_exe, 0x14c, 0x10b)
    assert reference_sha == reference['builds']['x86']['sha256']
    assert reference['builds']['x86']['warnings'] == 0
    original_imports = inspect_imports(reference_exe, out / 'reference-imports.local.txt', ['kernel32.dll', 'advapi32.dll'])
    guard[str(reference_exe)] = reference_sha

    build = subprocess.run(['cmd', '/c', str(ROOT / 'work/build_borrowed_fps_value_x64.cmd'), str(out)],
                           cwd=ROOT, capture_output=True, text=True, timeout=180)
    (out / 'build-console.local.txt').write_text(build.stdout + build.stderr)
    assert build.returncode == 0, (build.returncode, build.stdout, build.stderr)
    log = (out / 'native-build.log').read_text()
    assert not re.search(r'\b(?:warning|error)\b', log, re.I), log
    native_exe = out / 'borrowed_fps_value_x64.exe'
    native_sha = verify_pe(native_exe, 0x8664, 0x20b)
    native_imports = inspect_imports(native_exe, out / 'native-imports.local.txt', ['kernel32.dll'])
    binary = native_exe.read_bytes().lower()
    for name in ('engine.dll', 'tier0.dll', 'vstdlib.dll', 'server.dll', 'filesystem_stdio.dll'):
        assert name.encode('ascii') not in binary
        assert name.encode('utf-16le') not in binary
    guard[str(native_exe)] = native_sha
    expected = expected_wire()
    expected_path = out / 'expected-fps.bin'
    expected_path.write_bytes(expected)
    guard[str(expected_path)] = sha(expected_path)
    assert Path(reference['expected_wire']).read_bytes() == expected
    guard[reference['expected_wire']] = reference['expected_wire_sha256']

    comparisons = []
    for index, original in enumerate(reference['runs']):
        for key in ('report', 'wire', 'map_wire', 'fps_wire'):
            assert sha(original[key]) == original[key + '_sha256']
            guard[original[key]] = original[key + '_sha256']
        assert Path(original['fps_wire']).read_bytes() == expected
        natives = []
        for repeat in range(2):
            wire = out / f'reference{index}-native{repeat}.fps.bin'
            # An intentionally small environment and no provider/path arguments
            # ensure this component's only task input is its disposable output.
            env = {'SystemRoot': os.environ['SystemRoot'], 'TEMP': str(out), 'TMP': str(out)}
            native = subprocess.run([str(native_exe), str(wire)], cwd=out, env=env,
                                    capture_output=True, text=True, timeout=30, creationflags=0x08000000)
            invocation = out / f'reference{index}-native{repeat}.execution.local.json'
            invocation.write_text(json.dumps(dict(args=native.args, returncode=native.returncode,
                                                  stdout=native.stdout, stderr=native.stderr), indent=2) + '\n')
            assert native.returncode == 0, (native.returncode, native.stdout, native.stderr)
            assert wire.read_bytes() == expected == Path(original['fps_wire']).read_bytes()
            guard[str(wire)] = sha(wire)
            guard[str(invocation)] = sha(invocation)
            natives.append(dict(wire=str(wire), sha256=sha(wire), execution=str(invocation), execution_sha256=sha(invocation)))
        comparisons.append(dict(original=original, native_runs=natives))
        print('PASS original five-state wire and two native borrowed-owner repeats', index, flush=True)
    for path in (out / 'native-build.log', console, out / 'native-imports.local.txt', out / 'reference-imports.local.txt'):
        guard[str(path)] = sha(path)
    verify_guards(guard)
    deps = json.loads((ROOT / 'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps) == 543
    for path, wanted in deps.items():
        assert sha(ROOT / path) == wanted, path
    result = dict(status='VERIFIED_BORROWED_NATIVE_FPS_VALUE_PARITY_TWO_BY_TWO',
                  verified_utc=datetime.now(timezone.utc).isoformat(), parent_receipt=str(PARENT), parent_sha256=PIN,
                  guarded_inputs=guard, protected_count=len(guard), original_runs=2, native_runs=4, states_per_run=5,
                  reference_receipt=str(reference_receipt), reference_receipt_sha256=sha(reference_receipt),
                  builds=dict(x86=dict(executable=str(reference_exe), sha256=reference_sha, warnings=0, direct_imports=original_imports),
                              x64=dict(executable=str(native_exe), sha256=native_sha, warnings=0, direct_imports=native_imports)),
                  comparisons=comparisons, expected=str(expected_path), expected_sha256=sha(expected_path),
                  editor_dependencies_unchanged=543, editor_rebuilt=False,
                  checks=['One existing native control owns all numeric/string data and payload. The new helper only borrows it.',
                          'Actual x64 owner/payload pointers exceed32bits; allocation identity/capacity4/live values checked each state; helper destruction preserves live owner; owner retires once and clears bytes.',
                          'Two original references, each compared with two native runs and independent expectations. Original full startup/retired-image/unmap/registry and ten mounted-whitelist helper states checked by unchanged verifier.'],
                  limitations=['Only default300/integer30/same30/reset/reset. Generic integer/float/queue/callback/registration semantics and native editor integration remain incomplete.',
                               'Prior test recorded two native runs; this new receipt supplies the requested four with borrowed ownership, without changing prior evidence.',
                               'No whole-map/plugin invocation, full provider callback lifetime, rendering/editor runtime verification or disabled-tracking repair.'])
    receipt = out / 'results.json'
    receipt.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(receipt=str(receipt), sha256=sha(receipt), builds=result['builds'], original_runs=2,
                          native_runs=4, protected_count=len(guard), editor_dependencies=543), indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
