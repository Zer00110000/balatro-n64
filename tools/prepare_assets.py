#!/usr/bin/env python3
"""Prepare exact PC artwork, localized descriptions, music and shader fields."""
from pathlib import Path
import argparse,json,os,re,shutil,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
from background import bank,menu_palette

ROOT=Path(__file__).resolve().parent.parent
parser=argparse.ArgumentParser()
parser.add_argument('--pc',type=Path,default=ROOT.parent/'analysis/pc/Assets')
parser.add_argument('--sdk',type=Path,default=Path(os.environ.get('N64_INST',ROOT.parent/'analysis/toolchain-root/opt/libdragon')))
parser.add_argument('--part',choices=['all','visual','audio','background','effects'],default='all')
args=parser.parse_args();PC=args.pc;SDK=args.sdk
os.environ['N64_INST']=str(SDK)
FS=ROOT/'filesystem';TMP=ROOT/'build/assets';FS.mkdir(exist_ok=True);TMP.mkdir(parents=True,exist_ok=True)
for n in ['cards','jokers','cards_small','jokers_small','ui','fonts','audio','background']:(FS/n).mkdir(exist_ok=True)

# The order matches JokerId in src/core.h. Values come from PC config/localization.
ITEMS=[
 ('j_joker',['4']),('j_greedy_joker',['3','Ouros']),('j_lusty_joker',['3','Copas']),
 ('j_wrathful_joker',['3','Espadas']),('j_gluttenous_joker',['3','Paus']),
 ('j_jolly',['8','Par']),('j_zany',['12','Trinca']),('j_mad',['10','Dois Pares']),
 ('j_crazy',['12','Sequência']),('j_droll',['10','Flush']),
 ('j_sly',['50','Par']),('j_wily',['100','Trinca']),('j_clever',['80','Dois Pares']),
 ('j_devious',['100','Sequência']),('j_crafty',['80','Flush']),
 ('j_half',['20','3']),('j_banner',['30']),('j_abstract',['3','@VALUE@']),
 ('j_scary_face',['30']),('j_fibonacci',['8']),('j_scholar',['4','20']),
 ('j_even_steven',['4']),('j_odd_todd',['31']),('j_smiley',['5']),('j_blue_joker',['2','@VALUE@']),
 ('j_duo',['2','Par']),('j_trio',['3','Trinca']),('j_family',['4','Quadra']),
 ('j_order',['3','Sequência']),('j_tribe',['2','Flush']),
 ('j_blackboard',['3','Espadas','Paus']),('j_acrobat',['3'])]

def run(cmd):
    r=subprocess.run([str(x) for x in cmd],capture_output=True,text=True)
    if r.returncode:raise RuntimeError(' '.join(map(str,cmd))+'\n'+r.stdout+r.stderr)

def sprite(name,image,folder):
    stage=TMP/folder;stage.mkdir(exist_ok=True)
    p=stage/(name+'.png');image.save(p)
    run([SDK/'bin/mksprite','--format','RGBA16','--compress','1','-o',FS/folder,p])

def visual():
    loc=(PC/'localization/pt_BR.lua').read_text();game=(PC/'game.lua').read_text()
    tex=PC/'resources/textures/1x';faces=Image.open(tex/'8BitDeck.png').convert('RGBA')
    centers=Image.open(tex/'Enhancers.png').convert('RGBA');base=centers.crop((71,0,142,95))
    for suit in range(4):
        for rank in range(13):
            image=base.copy();image.alpha_composite(faces.crop((rank*71,suit*95,(rank+1)*71,(suit+1)*95)))
            sprite(f'card{suit*13+rank:02}',image,'cards')
    sprite('back',centers.crop((0,0,71,95)),'ui')
    for name in ['balatro','ShopSignAnimation']:
        img=Image.open(tex/(name+'.png')).convert('RGBA')
        if name=='ShopSignAnimation':img=img.crop((0,0,113,57))
        sprite(name,img,'ui')
    blinds=Image.open(tex/'BlindChips.png').convert('RGBA')
    for name,row in [('small',0),('big',1),('boss',8)]:sprite(name,blinds.crop((0,row*34,34,(row+1)*34)),'ui')
    atlas=Image.open(tex/'Jokers.png').convert('RGBA');records=[]
    for index,(key,values) in enumerate(ITEMS):
        m=re.search(r'^\s*'+re.escape(key)+r'\s*=\s*\{([^\n]+)',game,re.M)
        if not m:raise ValueError('Missing PC definition '+key)
        definition=m.group(1)
        p=re.search(r'pos\s*=\s*\{x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)',definition)
        x,y=map(int,p.groups());sprite(f'joker{index:02}',atlas.crop((x*71,y*95,(x+1)*71,(y+1)*95)),'jokers')
        b=re.search(r'^            '+re.escape(key)+r'=\{\n(.*?)^            \},',loc,re.M|re.S).group(1)
        name=re.search(r'name="(.*?)"',b).group(1)
        textblock=re.search(r'text=\{\n(.*?)^                \},',b,re.M|re.S).group(1)
        lines=re.findall(r'"((?:[^"\\]|\\.)*)"',textblock)
        lines=[re.sub(r'\{[^}]*\}','',line) for line in lines]
        text=' '.join(lines)
        for i,value in enumerate(values,1):text=text.replace(f'#{i}#',value)
        if re.search(r'#\d+#',text):raise ValueError('Unresolved description '+key+': '+text)
        records.append(dict(key=key,name=name,text=text,cost=int(re.search(r'\bcost\s*=\s*(\d+)',definition).group(1)),rarity=int(re.search(r'\brarity\s*=\s*(\d+)',definition).group(1))))
    (ROOT/'assets_manifest.json').write_text(json.dumps(records,ensure_ascii=False,indent=2))
    header=['/* Generated from the supplied PC data. */','#ifndef BALATRO_DATA_H','#define BALATRO_DATA_H',
            'typedef struct {const char *key,*name,*text; int cost,rarity;} JokerData;',
            'static const JokerData JOKER_DATA[32]={']
    for r in records:
        header.append('{'+','.join([json.dumps(r[k],ensure_ascii=False) for k in ['key','name','text']]+[str(r['cost']),str(r['rarity'])])+'},')
    header+=['};','#endif']
    (ROOT/'src/data.h').write_text('\n'.join(header)+'\n',encoding='utf-8')
    font=PC/'resources/fonts/m6x11plus.ttf'
    for name,size in [('small',11),('body',14),('large',20)]:
        tmp=TMP/(name+'.ttf');shutil.copyfile(font,tmp)
        run([SDK/'bin/mkfont','--size',str(size),'--range','20-FF','--range','2022-2022','--monochrome','--no-kerning','--outline','0','--compress','1','-o',FS/'fonts',tmp])
    print('Prepared 52 cards, 32 Jokers, original UI art and 3 font sizes',flush=True)

def effects():
    # At 38x51 a point-filtered card fits in one 4 KiB TMEM load. Keep the
    # original 71x95 artwork separately for the title, collection and inspection.
    tex=PC/'resources/textures/1x'
    faces=Image.open(tex/'8BitDeck.png').convert('RGBA')
    centers=Image.open(tex/'Enhancers.png').convert('RGBA')
    base=centers.crop((71,0,142,95))
    for suit in range(4):
        for rank in range(13):
            image=base.copy();image.alpha_composite(faces.crop((rank*71,suit*95,(rank+1)*71,(suit+1)*95)))
            sprite(f'card{suit*13+rank:02}',image.resize((38,51),Image.Resampling.NEAREST),'cards_small')
    game=(PC/'game.lua').read_text();art=Image.open(tex/'Jokers.png').convert('RGBA')
    for i,(key,_) in enumerate(ITEMS):
        definition=re.search(r'^\s*'+re.escape(key)+r'\s*=\s*\{([^\n]+)',game,re.M).group(1)
        x,y=map(int,re.search(r'pos\s*=\s*\{x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)',definition).groups())
        sprite(f'joker{i:02}',art.crop((x*71,y*95,(x+1)*71,(y+1)*95)).resize((38,51),Image.Resampling.NEAREST),'jokers_small')
    sprite('back_small',centers.crop((0,0,71,95)).resize((38,51),Image.Resampling.NEAREST),'ui')
    from flames import atlas
    for colour,rgb,identity in [('blue',(0,147,255),31),('red',(254,95,85),37)]:
        for level,amount in enumerate((1.5,3.5,6.0)):
            sprite(f'flame_{colour}{level}',atlas(amount,rgb,identity),'ui')
    tmp=TMP/'tiny.ttf';shutil.copyfile(PC/'resources/fonts/m6x11plus.ttf',tmp)
    run([SDK/'bin/mkfont','--size','9','--range','20-FF','--range','2022-2022','--monochrome','--no-kerning','--outline','0','--compress','1','-o',FS/'fonts',tmp])
    records=json.loads((ROOT/'assets_manifest.json').read_text())
    game=(PC/'game.lua').read_text()
    for r in records:
        definition=re.search(r'^\s*'+re.escape(r['key'])+r'\s*=\s*\{([^\n]+)',game,re.M).group(1)
        r['unlocked_initially']=bool(re.search(r'unlocked\s*=\s*true',definition))
        condition=re.search(r'unlock_condition\s*=\s*\{([^}]+)',definition)
        r['unlock_condition']=condition.group(1).strip() if condition else None
    (ROOT/'assets_manifest.json').write_text(json.dumps(records,ensure_ascii=False,indent=2))
    menu=[]
    from content import NEW_JOKERS
    native={r['key']:i for i,r in enumerate(records)}
    native.update({'j_'+key:i for i,(key,_) in enumerate(NEW_JOKERS,32)})
    for line in game.splitlines():
        if not re.search(r'unlocked\s*=\s*false',line) or re.search(r'demo\s*=\s*true',line):continue
        kind=re.search(r'set\s*=\s*[\"\'](Joker|Voucher)[\"\']',line)
        if not kind:continue
        key=re.search(r'^\s*([a-z0-9_]+)\s*=',line)
        pos=re.search(r'pos\s*=\s*\{x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)',line)
        if not key or not pos:continue
        key=key.group(1);x,y=map(int,pos.groups())
        source=Image.open(PC/'resources/textures/1x'/('Jokers.png' if kind.group(1)=='Joker' else 'Vouchers.png')).convert('RGBA')
        sprite(f'title_locked{len(menu):02}',source.crop((x*71,y*95,(x+1)*71,(y+1)*95)),'ui')
        menu.append(dict(key=key,native_id=native.get(key,-1),blueprint=key=='j_blueprint',set=kind.group(1)))
    header=['/* Original PC locked Joker/Voucher menu pool. */','#ifndef BALATRO_MENU_DATA_H','#define BALATRO_MENU_DATA_H',
        'typedef struct {const char *key; int native_id; bool blueprint;} MenuCard;',
        'static const MenuCard MENU_CARDS[]={']
    for r in menu:header.append('{'+json.dumps(r['key'])+','+str(r['native_id'])+','+str(r['blueprint']).lower()+'},')
    header+=['};','enum {MENU_CARD_COUNT=sizeof(MENU_CARDS)/sizeof(MENU_CARDS[0])};','#endif']
    (ROOT/'src/menu_data.h').write_text('\n'.join(header)+'\n')
    (ROOT/'menu_manifest.json').write_text(json.dumps(menu,indent=2))
    print('Prepared original shader flames, small HUD font and PC unlock metadata',flush=True)

def audio():
    sources=sorted((PC/'resources/sounds').glob('*.ogg'))
    common_samples=5552880
    pcm_effects={'button','cancel','highlight1','card1','cardSlide1','chips1','multhit1','coin1','win','negative','gold_seal','tarot1','tarot2','glass1','foil1','holo1','polychrome1','magic_crumple','cardFan2','crumple1','paper1'}
    def convert(p):
        dest=FS/'audio'/(p.stem+'.wav64')
        if dest.exists() and p.stem not in pcm_effects:return
        music=p.stem.startswith('music');wav=TMP/(p.stem+'.wav')
        cmd=['ffmpeg','-v','error','-y','-i',p]
        if music:cmd+=['-af',f'aresample=32000,atrim=end_sample={common_samples}','-ac','2']
        else:cmd+=['-ar','22050','-ac','1']
        cmd+=['-c:a','pcm_s16le',wav];run(cmd)
        # Short cues can overlap and restart at independent positions. PCM gives
        # each voice arbitrary seeking; long music keeps independent VADPCM streams.
        args=[SDK/'bin/audioconv64','--wav-compress','0' if p.stem in pcm_effects else '1']
        if music:args+=['--wav-loop','true']
        args+=['-o',FS/'audio',wav];run(args)
    with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(convert,sources))
    print('Prepared original audio:',len(sources),'WAV64 files',flush=True)

def backgrounds():
    for scene in ['menu','game']:
        dest=FS/'background'/(scene+'.ci8')
        if not dest.exists():dest.write_bytes(bank(scene))
        assert dest.stat().st_size==320*240*160
        print('Prepared seamless scalar animation:',scene,dest.stat().st_size,flush=True)
    (FS/'background/menu.pal').write_bytes(menu_palette())

if args.part in ['all','visual']:visual()
if args.part in ['all','background']:backgrounds()
if args.part in ['all','audio']:audio()
if args.part in ['all','effects']:effects()
print('Asset preparation finished',flush=True)
