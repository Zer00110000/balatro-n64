"""Check both native images with the tools in the supplied SDK."""
from pathlib import Path
import hashlib, struct, subprocess
def digest(b):
    return hashlib.sha256(b).hexdigest()
root=Path(__file__).resolve().parents[1]
assets=root/'filesystem'
allfiles={p.relative_to(assets).as_posix() for p in assets.rglob('*') if p.is_file()}
for lab in [False,True]:
    stem='Balatro_N64_v0.4.1'+('_LAB' if lab else '')
    build=root/('build-lab' if lab else 'build')
    path=root/(stem+'.z64')
    b=path.read_bytes()
    assert len(b)<=(64<<20) and len(b)%16384==0 and b[:4]==bytes.fromhex('80371240')
    assert b[0x3b:0x3e]==b'NED' and b[0x3f]==(2 if lab else 34)
    assert digest(b[64:4096])=='093581bf974de53755a97c65ad366a5bab48e9f02b80320ba5ba99b785c3d8b7'
    assert b[32:52].strip(bytes([0,32]))==(b'Balatro LAB 0.4.1' if lab else b'Balatro N64 0.4.1')
    nm=subprocess.check_output(['mips64-elf-nm',str(build/(stem+'.elf'))],text=True)
    assert (' T eeprom_write' in nm)==(not lab)
    assert (' T eeprom_read_bytes' in nm)==(not lab)
    assert (' T graphics_draw_text' in nm) or not lab
    dfs=(build/(stem+'.dfs')).read_bytes()
    assert b.find(dfs)>4096
    if lab:assert digest(dfs)==previous
    previous=digest(dfs)
    for item in ['lang/pt_BR.bin','faces/face51.sprite','jokers/joker68.sprite','items/item51.sprite','vouchers/v31.sprite','audio/music1.wav64','background/game.ci8']:
        extracted=subprocess.check_output(['dumpdfs','-e',str(path),item])
        assert extracted==(assets/item).read_bytes(),item
    print(f'{path.name} | {len(b):,} bytes | SHA256 {digest(b)}')
    print('IPL3 r8 signature, header, DFS payload, symbol list and seven extraction checks passed.')
print(len(allfiles),'assets. Both DragonFS images identical.',previous)
