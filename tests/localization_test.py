from pathlib import Path
import re,struct
R=Path(__file__).resolve().parent.parent
codes=['pt_BR','en-us','de','es_419','es_ES','fr','id','it','ja','ko','nl','pl','ru','zh_CN','zh_TW']
def hashkey(s):
 h=2166136261
 for b in s.encode():h=((h^b)*16777619)&0xffffffff
 return h
for code in codes:
 b=(R/'filesystem/lang'/f'{code}.bin').read_bytes();magic,n,reserved,length=struct.unpack_from('>4sHHI',b)
 assert magic==b'LOC3' and reserved==0 and len(b)==12+n*8+length
 entries=[struct.unpack_from('>II',b,12+i*8) for i in range(n)]
 assert entries==sorted(entries) and len({h for h,o in entries})==n
 blob=b[12+n*8:];texts={h:blob[o:blob.index(0,o)].decode() for h,o in entries}
 for group,count,fields in [('joker',69,['name','text']),('voucher',32,['name','text']),('boss',8,['name','text']),('planet',12,['name']),('hand',12,['name']),('suit',4,['name']),('rank',13,['name'])]:
  for i in range(count):
   for field in fields:
    text=texts[hashkey(f'{group}.{i}.{field}')]
    assert text and not re.search(r'#\d+#',text),(code,group,i,field)
 for group,ids in [('enh',range(1,9)),('seal',range(1,5)),('edition',range(1,5)),('item',list(range(22))+list(range(34,52))),('pack',range(1,6))]:
  for i in ids:
   for field in (['name'] if group=='pack' else ['name','text']):
    value=texts[hashkey(f'{group}.{i}.{field}')]
    assert value and not re.search(r'#\d+#',value),(code,group,i,field)
 for i in range(16,32):assert texts[hashkey(f'voucher.{i}.unlock')]
 for i in [25,26,27,28,29,31,62,63,64,65,66,67,68]:assert texts[hashkey(f'joker.{i}.unlock')]
 for scale in [1,2]:
  for face in ['small','body','large','tiny']:
   assert (R/'filesystem/fonts'/f'{code}_{scale}'/(face+'.font64')).stat().st_size>100
 print(code,n,'strings, entity descriptions and both font sizes passed.')
print('All 15 locale binaries passed.')
