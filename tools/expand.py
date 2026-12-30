"""Pack PC atlas cells for the native N64 game. Run after prepare_assets."""
from pathlib import Path
from PIL import Image
import json,os,subprocess,argparse,re
from content import NEW_JOKERS,TAROT,SPEC,SECRET,VOUCHERS
R=Path(__file__).resolve().parent.parent
parser=argparse.ArgumentParser()
parser.add_argument('--pc',type=Path,required=True)
parser.add_argument('--sdk',type=Path,default=os.environ.get('N64_INST'))
args=parser.parse_args()
PC=args.pc
game=(PC/'game.lua').read_text()
tmp=R/'build/atlas'
def tile(img,x,y):
 assert (x+1)*71<=img.width and (y+1)*95<=img.height
 return img.crop((x*71,y*95,(x+1)*71,(y+1)*95))
def sprite(img,folder,name,small=True):
 for suffix in (['','_small'] if small else ['']):
  foldername=folder+suffix
  path=tmp/foldername
  path.mkdir(parents=True,exist_ok=True)
  p=path/(name+'.png')
  (img.resize((38,51),Image.Resampling.NEAREST) if suffix else img).save(p)
  dest=R/'filesystem'/foldername
  dest.mkdir(exist_ok=True)
  subprocess.run([str(args.sdk/'bin/mksprite'),'--format','RGBA16','--compress','1','-o',str(dest),str(p)],capture_output=True,check=True)
def row(key):
 return re.search(r'^\s*'+key+r'\s*=\s*\{([^\n]+)',game,re.M).group(1)
def art(img,key):
 return tile(img,*map(int,re.search(r'pos\s*=\s*\{x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)',row(key)).groups()))
def atlas(name):return Image.open(PC/'resources/textures/1x'/(name+'.png')).convert('RGBA')
j=atlas('Jokers')
records=json.loads((R/'assets_manifest.json').read_text())[:32]
for i,(name,_) in enumerate(NEW_JOKERS,32):
 key='j_'+name
 card=art(j,key)
 if 'soul_pos' in row(key):
  x,y=map(int,re.search(r'soul_pos\s*=\s*\{x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)',row(key)).groups())
  card=Image.alpha_composite(card,tile(j,x,y))
 sprite(card,'jokers',f'joker{i:02}')
 meta={k:int(re.search(r'\b'+k+r'\s*=\s*(\d+)',row(key)).group(1)) for k in ['cost','rarity']}
 records.append(dict(key=key,**meta))
assert len(records)==69
(R/'assets_manifest.json').write_text(json.dumps(records,ensure_ascii=False,indent=2))
(R/'src/data.h').write_text('''/* PC costs and rarities. The localized text lives in lang/. */
#ifndef BALATRO_DATA_H
#define BALATRO_DATA_H
typedef struct {int cost,rarity;} JokerData;
static const JokerData JOKER_DATA[69]={
'''+''.join('{%d,%d}, /* %s */\n'%(r['cost'],r['rarity'],r['key']) for r in records)+'};\n#endif\n')
a=atlas('Tarots')
for i,k in enumerate(SECRET,9):sprite(art(a,k),'planets',f'planet{i:02}',False)
for i,k in enumerate(TAROT+['']*12+SPEC):
 if k:
  card=art(a,'c_'+k)
  if k=='soul':card=Image.alpha_composite(card,tile(atlas('Enhancers'),0,1))
  sprite(card,'items',f'item{i:02}',False)
a=atlas('Vouchers')
for i,k in enumerate(VOUCHERS):sprite(art(a,'v_'+k),'vouchers',f'v{i:02}',False)
a=atlas('boosters')
for n,k in enumerate(['arcana','celestial','standard','spectral','buffoon'],1):
 for size,b in enumerate(['normal','jumbo','mega']):
  sprite(art(a,'p_'+k+'_'+b+'_1'),'packs',f'p{size*5+n:02}',False)
a=atlas('Enhancers')
for i,(x,y) in enumerate([(1,0),(1,1),(2,1),(3,1),(5,1),(6,1),(5,0),(6,0),(4,1),(2,0),(5,4),(6,4),(4,4)]):
 sprite(tile(a,x,y),'layers',f'layer{i:02}')
a=atlas('8BitDeck')
for i in range(52):sprite(tile(a,i%13,i//13),'faces',f'face{i:02}')
print('Packed the new card layers, jokers, boosters, vouchers and consumables.')
