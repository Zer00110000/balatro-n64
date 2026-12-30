#!/usr/bin/env python3
"""Cache-line fixes for the pinned libdragon SDK revision.

Align RSP microcode objects to complete 16-byte VR4300 cachelines. This keeps
rounded RSP DMA reads from sharing padding with unrelated cached C globals.
Invalidate the initial mixer state after writing it back, as RSP owns it next.
Align following data sections as well, so rounded DMA cannot share a line with
the allocator's cached globals immediately after a microcode data segment.
Idempotent; rebuild/reinstall libdragon and relink the ROM afterwards.
"""
from pathlib import Path
import sys
root=Path(sys.argv[1]).resolve()
p=root/'n64.mk';s=p.read_text()
if '--set-section-alignment .data=8' in s:
    assert s.count('--set-section-alignment .data=8')==2
    p.write_text(s.replace('--set-section-alignment .data=8','--set-section-alignment .data=16'))
p=root/'src/audio/mixer.c';s=p.read_text()
old='data_cache_hit_writeback(mixer_state, MIXER_STATE_SIZE);'
if old in s:
    assert s.count(old)==1
    p.write_text(s.replace(old,'data_cache_hit_writeback_invalidate(mixer_state, MIXER_STATE_SIZE);'))
p=root/'n64.ld';s=p.read_text()
if '.data : {' in s:
    assert s.count('.data : {')==1
    p.write_text(s.replace('.data : {','.data : SUBALIGN(16) {'))
print('SDK RSP alignment and mixer cache ownership fixes applied')
