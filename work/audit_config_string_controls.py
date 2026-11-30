"""Authenticate complete pending string-control paths and real CRT wrappers."""
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_inherited_rules_services import audit

GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
def audit_config(directory):
    inventory=audit(directory)
    image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',directory/'string-control-reference.local.txt',[
        ('whole primary string setter',0x10386310,0x10386456),
        ('whole flags predicate',0x103861a0,0x103861b3),
        ('whole color scan conversion',0x10386240,0x10386305),
        ('whole numeric bounds clamp',0x10386460,0x1038649a),
        ('whole three-argument control overload',0x10387050,0x103870b7),
        ('whole four-argument control overload',0x103870c0,0x1038712a),
        ('whole legacy numeric conversion wrapper',0x103ed7cb,0x103ed7de),
        ('whole legacy scan wrapper',0x103efa4d,0x103efa6f),
        ('whole legacy string scan stream wrapper',0x103ef9df,0x103efa4d),
        ('legacy integer scan implementation region and adjacent helpers',0x103f9df3,0x103fae50)])
    assert image.string(0x1047f7cc)=='%i %i %i %i'
    assert [image.word(0x10529024+p) for p in (8,0x30,0x40,0x44)]==[0x103861a0,0x10386310,0x10386460,0x103869c0]
    assert image.word(0x105f728c)==0x1043f620
    return image,spans,inventory
