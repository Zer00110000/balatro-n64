#!/usr/bin/env python3
"""Validate the isolated NATIVE_QA scoring scene recorded by the N64 emulator."""
from pathlib import Path
import re,sys
text=Path(sys.argv[1]).read_text(errors='replace')
assert '4194304 bytes RDRAM' in text or 'RAM=4194304' in text
assert not re.search(r'ASSERTION FAILED|CPU Exception|not cache coherent|missing cache invalidation',text,re.I)
events=[tuple(map(int,m)) for m in re.findall(r'SCORE step=(\d+) kind=(\d+) card=(-?\d+) joker=(-?\d+) amount=(\d+) chips=(\d+) mult=(\d+)',text)]
assert len(events)==20, len(events)
assert [e[0] for e in events]==list(range(20))
assert events[0][1:]==(0,-1,-1,0,60,7)
for card in range(4):
    a,b,c,d=events[1+4*card:5+4*card]
    assert a[1:5]==(1,card,-1,11)
    assert b[1:5]==(2,card,0,20)
    assert c[1:5]==(3,card,0,4)
    assert d[1:5]==(3,card,3,8)
for previous,event in zip(events,events[1:]):
    _,kind,card,joker,amount,chips,mult=event
    if kind in (1,2):assert chips==previous[5]+amount and mult==previous[6]
    if kind==3:assert chips==previous[5] and mult==previous[6]+amount
    if kind==4:assert chips==previous[5] and mult==previous[6]*amount
assert events[17][1:]==(3,-1,1,4,184,59)
assert events[18][1:]==(4,-1,2,2,184,118)
assert events[19][1:]==(2,-1,4,120,304,118)
assert 'Screen=4 ante=1 blind=0 money=10 score=35872' in text
assert 'Screen=5 ante=1 blind=0 money=10 score=35872' in text
print('Native 4 MiB scene: 20 contributions, correct source order, 304 x 118 = 35,872; reward/shop; no cache/exception errors.')
