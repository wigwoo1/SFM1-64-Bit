"""Compare the bounded native fps value/reset component with fresh original runs."""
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

ROOT = Path(__file__).resolve().parent.parent
TEST = Path('D:/SFM64-development-tests')
PRIOR = TEST / '20261203-fps-lifecycle2/verify-y8aa49c6/results.json'
PRIOR_SHA = 'd7d40e729e5c59ec7d93defa4c0232a594dffde52990a7ce32d0941ccd28e893'
ORIGINAL_EXE_SHA = '112956b007a95ef5650c438c51825fd76f693ca12adeef671c72ff222a039fdd'
DUMPBIN = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def u32(value):
    return struct.pack('<I', value)


def text(value):
    encoded = value.encode('ascii')
    return u32(len(encoded)) + encoded


def expected_wire():
    data = u32(5)
    for index, value in enumerate((300, 30, 30, 300, 300)):
        data += struct.pack('<Iif', index, value, float(value)) + text(str(value))
    return data


def verify_pe(path, machine, magic):
    raw = Path(path).read_bytes()
    pe = struct.unpack_from('<I', raw, 60)[0]
    assert raw[pe:pe + 4] == b'PE\0\0'
    assert struct.unpack_from('<H', raw, pe + 4)[0] == machine
    assert struct.unpack_from('<H', raw, pe + 24)[0] == magic
    optional = pe + 24
    stack = struct.unpack_from('<Q' if machine == 0x8664 else '<I', raw,
                               optional + (72 if machine == 0x8664 else 72))[0]
    assert stack == 8388608
    assert b'asInvoker' in raw
    return hashlib.sha256(raw).hexdigest()


def include_closure(path, result):
    path = Path(path).resolve()
    key = str(path)
    if key in result:
        return
    result[key] = sha(path)
    if path.suffix.lower() in ('.h', '.cpp'):
        source = path.read_text(encoding='utf-8')
        for include in re.findall(r'^\s*#include\s*"([^"\r\n]+)"', source, re.M):
            include_closure(path.parent / include, result)


def main(output_root):
    output_root = Path(output_root).resolve()
    assert output_root.is_relative_to(TEST.resolve()), 'use a dedicated D: test directory'
    output_root.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix='native-fps-parity-', dir=output_root))
    print(run, flush=True)

    assert sha(PRIOR) == PRIOR_SHA
    prior = json.loads(PRIOR.read_text())
    guard = dict(prior['guarded_inputs'])
    assert len(guard) == 8410, len(guard)
    guard[str(PRIOR)] = PRIOR_SHA
    reference_exe = Path(prior['builds']['x86']['executable'])
    assert sha(reference_exe) == ORIGINAL_EXE_SHA
    guard[str(reference_exe)] = ORIGINAL_EXE_SHA
    assert len(prior['runs']) == 2
    for item in prior['runs']:
        for key in ('report', 'wire', 'map_wire', 'fps_wire'):
            guard[item[key]] = item[key + '_sha256']
    guard[prior['expected_wire']] = prior['expected_wire_sha256']

    for name in ('native_fps_value_parity_fixture.h',
                 'probe_native_fps_value_parity.cpp',
                 'build_native_fps_value_parity_x64.cmd',
                 'verify_native_fps_value_parity.py'):
        include_closure(ROOT / 'work' / name, guard)

    source_deps = json.loads((ROOT / 'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(source_deps) == 543
    for path, digest in source_deps.items():
        assert sha(ROOT / path) == digest, path

    # Re-run the unmodified x86 original-reference gate in this task's private
    # output. It exercises real startup, registration, five setter/reset states,
    # module unregistration, control retirement and all admitted map checks.
    reference_dir = run / 'original-reference'
    reference_dir.mkdir()
    cmd = subprocess.run([sys.executable, str(ROOT / 'work/verify_fps_map_reference.py'), str(reference_dir)],
                         cwd=ROOT, capture_output=True, text=True, timeout=900)
    (run / 'original-verifier-console.local.txt').write_text(cmd.stdout + cmd.stderr)
    assert cmd.returncode == 0, (cmd.returncode, cmd.stdout[-3000:], cmd.stderr[-3000:])
    receipts = list(reference_dir.glob('verify-*/results.json'))
    assert len(receipts) == 1
    receipt = receipts[0]
    ref = json.loads(receipt.read_text())
    assert ref['status'] == 'VERIFIED_ORIGINAL_REGISTERED_FPS_LIFECYCLE'
    assert len(ref['runs']) == 2 and ref['original_runs'] == 2 and ref['states_per_run'] == 5
    assert ref['builds']['x86']['warnings'] == 0
    fresh_reference_exe = Path(ref['builds']['x86']['executable'])
    assert sha(fresh_reference_exe) == ref['builds']['x86']['sha256']
    verify_pe(fresh_reference_exe, 0x14c, 0x10b)
    reference_expected = expected_wire()
    assert Path(ref['expected_wire']).read_bytes() == reference_expected
    guard[str(receipt)] = sha(receipt)
    for item in ref['runs']:
        for key in ('report', 'wire', 'map_wire', 'fps_wire'):
            assert sha(item[key]) == item[key + '_sha256']
            guard[item[key]] = item[key + '_sha256']
    guard[ref['expected_wire']] = ref['expected_wire_sha256']
    guard[str(fresh_reference_exe)] = ref['builds']['x86']['sha256']

    build = subprocess.run(['cmd', '/c', str(ROOT / 'work/build_native_fps_value_parity_x64.cmd'), str(run)],
                           cwd=ROOT, capture_output=True, text=True, timeout=300)
    (run / 'native-build-console.local.txt').write_text(build.stdout + build.stderr)
    assert build.returncode == 0, (build.returncode, build.stdout, build.stderr)
    log = (run / 'native-x64-build.log').read_text()
    assert not re.search(r'\b(?:warning|error)\b', log, re.I), log
    native_exe = run / 'native_fps_value_parity_x64.exe'
    native_sha = verify_pe(native_exe, 0x8664, 0x20b)
    imports = subprocess.run([str(DUMPBIN), '/nologo', '/imports', str(native_exe)],
                             capture_output=True, text=True, timeout=60, check=True).stdout
    dlls = [value.lower() for value in re.findall(r'^\s+([\w.-]+\.dll)\s*$', imports, re.M | re.I)]
    assert dlls == ['kernel32.dll'], dlls
    lowered = native_exe.read_bytes().lower()
    forbidden = (b'tier0.dll', b'vstdlib.dll', b'filesystem_stdio.dll', b'engine.dll',
                 b'server.dll', b'fps_max')
    assert not any(name in lowered for name in forbidden)
    guard[str(native_exe)] = native_sha

    native_runs = []
    for repeat in range(2):
        wire = run / f'native-repeat{repeat}.fps.bin'
        execution = subprocess.run([str(native_exe), str(wire)], cwd=run,
                                   capture_output=True, text=True, timeout=30)
        stdout = run / f'native-repeat{repeat}.stdout.local.txt'
        stderr = run / f'native-repeat{repeat}.stderr.local.txt'
        stdout.write_text(execution.stdout)
        stderr.write_text(execution.stderr)
        invocation = run / f'native-repeat{repeat}.execution.local.json'
        invocation.write_text(json.dumps(dict(command=[str(native_exe), str(wire)], returncode=execution.returncode), indent=2) + '\n')
        assert execution.returncode == 0, (repeat, execution.returncode, execution.stdout, execution.stderr)
        assert wire.read_bytes() == reference_expected
        guard[str(wire)] = sha(wire)
        native_runs.append(dict(executable=str(native_exe), wire=str(wire), wire_sha256=sha(wire),
                                invocation=str(invocation), stdout=str(stdout), stderr=str(stderr)))

    for path, digest in guard.items():
        assert sha(path) == digest, path
    for path, digest in source_deps.items():
        assert sha(ROOT / path) == digest, path

    result = dict(status='VERIFIED_BOUNDED_NATIVE_FPS_VALUE_PARITY',
                  verified_utc=datetime.now(timezone.utc).isoformat(),
                  prior_receipt=str(PRIOR), prior_receipt_sha256=PRIOR_SHA,
                  original_reference=dict(receipt=str(receipt), receipt_sha256=sha(receipt),
                                          frozen_executable=str(reference_exe), frozen_executable_sha256=ORIGINAL_EXE_SHA,
                                          freshly_built_executable=str(fresh_reference_exe),
                                          freshly_built_executable_sha256=ref['builds']['x86']['sha256'],
                                          warnings=0, runs=ref['runs'], expected_wire=str(ref['expected_wire']),
                                          expected_wire_sha256=ref['expected_wire_sha256']),
                  native_x64=dict(executable=str(native_exe), sha256=native_sha, warnings=0,
                                  machine='AMD64/PE32+', direct_imports=dlls, runs=native_runs),
                  predicted_states=[dict(index=i, integer=n, number=float(n), string=str(n))
                                    for i, n in enumerate((300, 30, 30, 300, 300))],
                  native_runs=2, original_runs=2, original_states_per_run=5,
                  guarded_inputs=guard, guarded_input_count=len(guard),
                  editor_dependencies_unchanged=len(source_deps), editor_rebuilt=False,
                  limitations=['This verifies only the bounded native value owner and five admitted values/resets.',
                               'Native registration, application startup/shutdown scheduling, generic control behavior and editor integration remain unverified.'])
    output = run / 'results.json'
    output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(receipt=str(output), sha256=sha(output), native_executable=str(native_exe),
                          native_sha256=native_sha, original_runs=2, native_runs=2,
                          states_per_original_run=5, editor_dependencies_unchanged=len(source_deps),
                          guarded_inputs=len(guard)), indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
