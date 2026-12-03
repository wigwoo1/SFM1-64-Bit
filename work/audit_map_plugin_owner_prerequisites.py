"""Authenticate map plugin ownership after exact frozen-audit restoration.

Static inspection only. No original DLL load, plugin execution, or map call.
The historical caller audit's interpretation is superseded by the separate
tracking Error correction; its frozen bytes must remain unchanged.
"""
import hashlib
import json
import struct
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from audit_game_service_player_limits import ENGINE, ROOT, SERVER, TEST, import_at
from verify_sliding_door_spawn import verify_installed_ranges

PARENT = TEST / '20261203-native-fps-value-parity/verification/native-fps-parity-5ozl98id/results.json'
PARENT_SHA = '87f336dd6ae05bea13f83379c1854096b07e426c1f6e21e0faafbcb0f236f231'
CORRECTION = TEST / '20261203-map-entry-tracking-admission2/audit-m0eoccau/results.json'
CORRECTION_SHA = '833a559d88aa9182c1e36a3195698301501939b2feae5a981647a197f9d7472d'
FRESH_CORRECTION = TEST / '20261203-tracking-correction-reconciled/audit-wn5muh93/results.json'
FRESH_CORRECTION_SHA = '5e9baa1c0d71edc6831772e063b2166329666e2dffb0f70275c0511b2820367b'
RESTORATION = TEST / '20261203-frozen-audit-reconciliation/restoration.local.json'
FROZEN_AUDIT_SHA = '335145f9065101ff08d7ff44705c9e0cfe8597805428b496556d68748346acb6'
CHANGED_AUDIT_SHA = '649f096cf5c75dabda38c60e54d00843b108e1e29e4d0577845c12d6c8c58de1'
ENGINE_RANGES = [
    ('whole map entry', 0x1011ee10, 0x1011f771),
    ('normal initialization plugin decision window', 0x1011d7f7, 0x1011d82b),
    ('whole plugin owner accessor', 0x10121cf0, 0x10121cf6),
    ('whole plugin exit-registration initializer', 0x1030baf0, 0x1030bafc),
    ('whole plugin interface registration', 0x1030bb00, 0x1030bb15),
    ('whole plugin exit cleanup', 0x10316aa0, 0x10316ab4),
    ('whole vector storage cleanup', 0x10002120, 0x10002181),
    ('whole plugin record unload', 0x10121d00, 0x10121d5e),
    ('whole plugin record load', 0x10121d60, 0x10121edd),
    ('whole explicit plugin unloading loop', 0x10122980, 0x101229fe),
    ('whole plugin list purge', 0x10122da0, 0x10122e62),
    ('whole plugin record creation and admission', 0x10122e70, 0x10122f2b),
    ('whole plugin discovery and helper acquisition', 0x10122fe0, 0x10123111),
    ('whole factory export resolver', 0x102521a0, 0x102521ba),
    ('constructor traversal', 0x102e426b, 0x102e428b),
]
SERVER_RANGES = [
    ('whole helper-check registration', 0x10420f50, 0x10420f65),
    ('whole helper-check singleton factory', 0x101d8200, 0x101d8206),
]


def sha(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def verify_guards(guard):
    for path, wanted in guard.items():
        assert sha(path) == wanted, path


def occurrences(image, value):
    needle = struct.pack('<I', value)
    result = []
    for rva, size, offset in image.sections:
        block = image.b[offset:offset + size]
        at = -1
        while (at := block.find(needle, at + 1)) != -1:
            result.append(hex(image.base + rva + at))
    return result


def main(parent):
    parent = Path(parent).resolve()
    assert parent.is_relative_to(TEST.resolve())
    parent.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix='audit-', dir=parent))
    print(out, flush=True)
    assert sha(PARENT) == PARENT_SHA
    accepted = json.loads(PARENT.read_text())
    guard = dict(accepted['guarded_inputs'])
    assert len(guard) == 8438
    guard[str(PARENT)] = PARENT_SHA
    for receipt, digest in ((CORRECTION, CORRECTION_SHA), (FRESH_CORRECTION, FRESH_CORRECTION_SHA)):
        assert sha(receipt) == digest
        correction = json.loads(receipt.read_text())
        assert correction['status'] == 'VERIFIED_STATIC_CALLER_CONTRACTS_WITH_TRACKING_ERROR_CORRECTION'
        assert correction['tracking_import'] == [dict(iat='0x10046214', module='tier0.dll', symbol='Error')]
        guard[str(receipt)] = digest
        # Preserve all hashes as declared; reject conflicting authorities.
        for name, wanted in correction['guarded_inputs'].items():
            assert name not in guard or guard[name] == wanted, name
            guard[name] = wanted
    restoration = json.loads(RESTORATION.read_text())
    assert restoration['status'] == 'EXACT_FROZEN_SOURCE_RESTORED'
    assert restoration['restored_sha256'] == FROZEN_AUDIT_SHA
    assert sha(ROOT / 'work/audit_map_entry_caller_invariants.py') == FROZEN_AUDIT_SHA
    assert sha(restoration['changed_copy']) == CHANGED_AUDIT_SHA
    guard[str(RESTORATION)] = sha(RESTORATION)
    guard[restoration['changed_copy']] = CHANGED_AUDIT_SHA
    restored_copy = RESTORATION.parent / 'audit_map_entry_caller_invariants.restored.local.py'
    assert sha(restored_copy) == FROZEN_AUDIT_SHA
    guard[str(restored_copy)] = FROZEN_AUDIT_SHA
    guard[str(Path(__file__).resolve())] = sha(__file__)
    verify_guards(guard)
    print('PASS preserved evidence chain and exact frozen audit restoration', flush=True)

    image, engine_spans = verify_installed_ranges(ENGINE, out / 'engine-plugin.local.txt', ENGINE_RANGES)
    server, server_spans = verify_installed_ranges(SERVER, out / 'server-helper.local.txt', SERVER_RANGES)
    ins = {row['address']: row['instruction'] for span in engine_spans for row in span['instructions']}
    checks = {
        0x1011d819: 'jne         1011D826',
        0x1011d821: 'call        10122FE0',
        0x1011ee56: 'jne         1011EE6A',
        0x1011ee5f: 'mov         ecx,dword ptr ds:[104025FCh]',
        0x1011ee65: 'call        10122FE0',
        0x10121cf0: 'mov         eax,10402604h',
        0x1030baf0: 'push        10316AA0h',
        0x1030baf5: 'call        102DE494',
        0x1030bb05: 'push        10121CF0h',
        0x10316aaa: 'mov         ecx,10402608h',
        0x10316aaf: 'jmp         10002120',
        0x10122fee: 'call        10122DA0',
        0x10123008: 'je          101230EC',
        0x101230c6: 'call        10122E70',
        0x101230f1: 'mov         eax,dword ptr ds:[1066CA80h]',
        0x101230f7: 'call        102521A0',
        0x10123103: 'call        eax',
        0x10123109: 'mov         dword ptr [esi+18h],eax',
        0x10121da2: 'mov         edx,dword ptr [edx+70h]',
        0x10121dcd: 'mov         edi,eax',
        0x10121e7b: 'call        edx',
        0x10122dcd: 'call        eax',
        0x10122de7: 'call        edx',
    }
    for address, expected in checks.items():
        assert ins[address] == expected, (hex(address), ins.get(address), expected)
    assert image.word(0x104025fc) == 0x10402604
    assert image.word(0x10402604) == 0x10349b34
    assert all(image.word(address) == 0 for address in range(0x10402608, 0x10402620, 4))
    locator = image.word(0x10349b30)
    assert image.word(locator + 4) == 0
    assert image.string(image.word(locator + 12) + 8) == '.?AVCServerPlugin@@'
    assert image.string(0x10349bfc) == 'ISERVERPLUGINHELPERS001'
    assert image.string(0x10349bec) == 'addons/*.vdf'
    assert image.string(0x10349bac) == 'PluginHelpersCheck001'
    assert image.string(0x1031c694) == 'GAME'
    for address, version in ((0x103498c0, 3), (0x103498a4, 2), (0x10349888, 1)):
        assert image.string(address) == f'ISERVERPLUGINCALLBACKS00{version}'
    assert image.word(0x1031b20c) == 0x1030baf0
    assert image.word(0x1031b210) == 0x1030bb00
    refs = {hex(value): occurrences(image, value) for value in (0x10402604, 0x1030baf0, 0x1030bb00)}
    assert refs['0x10402604'] == ['0x10121cf1', '0x10316aa2', '0x104025fc']
    assert refs['0x1030baf0'] == ['0x1031b20c'] and refs['0x1030bb00'] == ['0x1031b210']

    assert server.string(0x104bec04) == 'PluginHelpersCheck001'
    assert server.word(0x105c9754) == 0x104bec00
    assert server.word(0x104bec00) == 0x1023de60
    server_locator = server.word(0x104bebfc)
    assert server.word(server_locator + 4) == 0
    assert server.string(server.word(server_locator + 12) + 8) == '.?AVCPluginHelpersCheck@@'
    server_ins = {row['address']: row['instruction'] for span in server_spans for row in span['instructions']}
    assert server_ins[0x10420f50] == 'push        104BEC04h'
    assert server_ins[0x10420f55] == 'push        101D8200h'
    assert server_ins[0x101d8200] == 'mov         eax,105C9754h'
    resolver_import = import_at(image, 0x1031a228)
    assert resolver_import[0].lower() == 'kernel32.dll' and resolver_import[1] == 'GetProcAddress'

    contracts = [
        dict(status='STATIC_PROVEN', subject='shared owner', detail='Engine global104025FC initially points to static object10402604; primary vptr10349B34/RTTI CServerPlugin. Accessor10121CF0 returns this same object. No per-call owner allocation is implied.'),
        dict(status='STATIC_PROVEN', subject='registration and exit', detail='Table1031B20C registers exit cleanup10316AA0 through1030BAF0; next selected table1031B210 registers ISERVERPLUGINHELPERS001 through1030BB00/accessor10121CF0. This is local order conditional on reaching the CRT traversal, not complete runtime/bootstrap proof.'),
        dict(status='STATIC_PROVEN', subject='two loader admissions', detail='Normal-init window calls10122FE0 when -NoLoadPluginsForClient is absent. Early map prefix can call it when present and receiver byte268 is false, setting that byte first. No general plugin-free bootstrap is proved by skipping just the map branch.'),
        dict(status='STATIC_PROVEN', subject='empty directory still needs game module', detail='After purge/discovery, no-file branch jumps10123008->101230EC, then reads module1066CA80, resolves CreateInterface and calls it for PluginHelpersCheck001, storing borrowed result in owner+18. No null-factory guard occurs before that call.'),
        dict(status='STATIC_PROVEN', subject='actual helper-check provider', detail='Installed server registration10420F50 names PluginHelpersCheck001, factory101D8200 returns static105C9754, vptr104BEC00/RTTI CPluginHelpersCheck. This authenticates static identity; actual factory call and method behavior have not been exercised here.'),
        dict(status='STATIC_PROVEN', subject='loaded plugin lifetime', detail='Record loader uses real filesystem module-load slot+70 then CreateInterface callbacks003/002/001. On successful callback lookup it invokes callback virtual0 with engine/game factories, then virtual10 for description. Record pointer+84 and module+8C must remain valid until actual unload. Callback behavior is delegated and unverified here.'),
        dict(status='STATIC_PROVEN', subject='cleanup domains', detail='Purge10122DA0 and record-unload10121D00 invoke live plugin virtual4 before real filesystem unload+74 and clear record aliases. Exit cleanup10316AA0 restores vptr then releases vector storage through10002120; it does not itself walk plugin callbacks. Required unload-before-storage-retirement scheduling remains unverified.'),
        dict(status='UNVERIFIED', subject='runtime scheduling', detail='No original plugin loader, full game acquisition, whole map or editor ran in this audit. Production constructor/registration/Init/Shutdown/exit schedule and arbitrary third-party plugin code remain unverified. Disabled-tracking CRC failure remains unresolved.'),
    ]
    for evidence in (out / 'engine-plugin.local.txt', out / 'server-helper.local.txt'):
        guard[str(evidence)] = sha(evidence)
    verify_guards(guard)
    deps = json.loads((ROOT / 'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps) == 543
    for path, wanted in deps.items():
        assert sha(ROOT / path) == wanted, path
    result = dict(status='VERIFIED_STATIC_MAP_PLUGIN_OWNER_PREREQUISITES', verified_utc=datetime.now(timezone.utc).isoformat(),
                  parent_receipt=str(PARENT), parent_sha256=PARENT_SHA, guarded_inputs=guard,
                  protected_count=len(guard), frozen_audit_sha256=FROZEN_AUDIT_SHA,
                  tracking_correction_receipt=str(FRESH_CORRECTION), tracking_correction_sha256=FRESH_CORRECTION_SHA,
                  engine=dict(path=str(ENGINE), sha256=sha(ENGINE), ranges=engine_spans),
                  server=dict(path=str(SERVER), sha256=sha(SERVER), ranges=server_spans),
                  resolver_import=resolver_import, absolute_pointer_search=refs, contracts=contracts,
                  editor_dependencies_unchanged=543, editor_rebuilt=False, builds=[], executables_run=[],
                  next_task='Verify actual server helper-check factory lifetime, then compose an empty-owned-directory loader reference only after genuine module/factory/filesystem/heap/registry prerequisites are authenticated. Do not load third-party plugins or run whole map speculatively.',
                  limitations=['Static-only evidence. Component FPS parity parent recorded two native runs; it did not satisfy the handoff requested four native repetitions or establish native registration.',
                               'The restored historical caller source retains its old wording verbatim for integrity; authoritative repeated-tracking behavior is the separately verified tier0!Error correction.',
                               'No new C++ implementation, editor/runtime/render test, publication or installation/session write.'])
    receipt = out / 'results.json'
    receipt.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(receipt=str(receipt), sha256=sha(receipt), protected_count=len(guard),
                          engine_ranges=len(engine_spans), server_ranges=len(server_spans), editor_dependencies=543), indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
