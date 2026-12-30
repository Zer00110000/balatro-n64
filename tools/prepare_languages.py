from pathlib import Path
import ast,argparse,json,os,re,struct,subprocess,shutil
from concurrent.futures import ThreadPoolExecutor
from lua_data import load
from native_ui import EXTRA
from extended_locale import add_content,HANDS,SECRET
ROOT=Path(__file__).resolve().parent.parent
parser=argparse.ArgumentParser(description='Convert the supplied PC locales and generate selective font atlases.')
parser.add_argument('--pc',type=Path,default=ROOT.parent/'analysis/pc/Assets')
parser.add_argument('--sdk',type=Path,default=os.environ.get('N64_INST'))
args=parser.parse_args();PC=args.pc;SDK=args.sdk
if not SDK:parser.error('Set N64_INST or pass --sdk.')
FS=ROOT/'filesystem';TMP=ROOT/'build/languages';TMP.mkdir(parents=True,exist_ok=True)
CODES=['pt_BR','en-us','de','es_419','es_ES','fr','id','it','ja','ko','nl','pl','ru','zh_CN','zh_TW'];NAMES=['Português','English','Deutsch','Español (México)','Español (España)','Français','Bahasa Indonesia','Italiano','日本語','한국어','Nederlands','Polski','Русский','简体中文','繁體中文']
HAND=['High Card','Pair','Two Pair','Three of a Kind','Straight','Flush','Full House','Four of a Kind','Straight Flush'];SUIT=['Hearts','Clubs','Diamonds','Spades'];BOSSES=['bl_manacle','bl_wall','bl_water','bl_needle','bl_psychic','bl_eye','bl_mouth','bl_final_vessel'];PLANETS=['c_pluto','c_mercury','c_uranus','c_venus','c_saturn','c_jupiter','c_earth','c_mars','c_neptune']
HAND+=HANDS;PLANETS+=SECRET
node=ast.parse((ROOT/'tools/prepare_assets.py').read_text());ITEMS=next(ast.literal_eval(x.value) for x in node.body if isinstance(x,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='ITEMS' for t in x.targets))
PT=load((PC/'localization/pt_BR.lua').read_text());jobs=[];audit={}
def clean(x):return re.sub(r'\{[^}]*\}','',str(x)).replace('’',"'").replace('•','|').replace('\n',' ')
def joined(t,cjk):return ('' if cjk else ' ').join(clean(v) for _,v in sorted(t.items()))
def hashkey(s):
 h=2166136261
 for b in s.encode():h=((h^b)*16777619)&0xffffffff
 return h
for ix,code in enumerate(CODES):
 loc=load((PC/'localization'/f'{code}.lua').read_text());d=loc['misc']['dictionary'];cjk=code in ['ja','ko','zh_CN','zh_TW'];strings={k:clean(v) for k,v in d.items() if isinstance(v,str)}
 strings.update({k:clean(v[ix]) for k,v in EXTRA.items()})
 for k,v in PT['misc']['dictionary'].items():
  if isinstance(v,str) and isinstance(d.get(k),str):strings[clean(v)]=clean(d[k])
 for group,keys,source in [('hand',HAND,'poker_hands'),('suit',SUIT,'suits_plural')]:
  for i,k in enumerate(keys):strings[f'{group}.{i}.name']=clean(loc['misc'][source][k])
 for i,k in enumerate(['2','3','4','5','6','7','8','9','10','Jack','Queen','King','Ace']):strings[f'rank.{i}.name']=clean(loc['misc']['ranks'].get(k,k))
 replace={PT['misc']['poker_hands'][k]:loc['misc']['poker_hands'][k] for k in HAND};replace.update({PT['misc']['suits_plural'][k]:loc['misc']['suits_plural'][k] for k in SUIT})
 for i,(key,values) in enumerate(ITEMS):
  item=loc['descriptions']['Joker'][key];text=joined(item['text'],cjk)
  for n,v in enumerate(values,1):text=text.replace(f'#{n}#',replace.get(v,v))
  assert not re.search(r'#\d+#',text),(code,key,text)
  strings[f'joker.{i}.name']=clean(item['name']);strings[f'joker.{i}.text']=text
  if 'unlock' in item:
   v=loc['misc']['poker_hands'][HAND[[1,3,7,4,5][i-25]]] if 25<=i<=29 else '200'
   strings[f'joker.{i}.unlock']=joined(item['unlock'],cjk).replace('#1#',v).replace('#2#','0')
 for i,k in enumerate(BOSSES):
  item=loc['descriptions']['Blind'][k];strings[f'boss.{i}.name']=item['name'];strings[f'boss.{i}.text']=joined(item['text'],cjk).replace('#1#','5')
 for i,k in enumerate(['bl_small','bl_big']):strings[f'blind.{i}.name']=loc['descriptions']['Blind'][k]['name']
 for i,k in enumerate(PLANETS):strings[f'planet.{i}.name']=loc['descriptions']['Planet'][k]['name']
 add_content(strings,loc,cjk,clean,joined)
 def V(k):return clean(d.get(k,k))
 aliases={'Jogar':V('b_play_cap'),'Coleção de curingas':V('b_collection'),'Controles':strings['controls'],'Pontos da rodada':strings['round_score'],'Pontue ao menos':V('ph_blind_score_at_least'),'Mãos':V('k_hud_hands'),'Descartes':V('k_hud_discards'),'Fichas':strings['chips'],'Multi':V('k_mult'),'Vendido':strings['sold'],'LOJA':strings['shop'],'Bloqueado':V('k_locked'),'Comum':V('k_common'),'Incomum':V('k_uncommon'),'Raro':V('k_rare'),'Carta de baralho':strings['card'],'Dinheiro insuficiente.':strings['error_money'],'Espaços de curinga ocupados.':V('k_no_room_ex'),'Escolha até cinco cartas.':strings['select_cards'],'Selecione de uma a cinco cartas.':strings['select_cards'],'Selecione as cartas para descartar.':strings['select_cards'],'Selecione até cinco cartas':strings['select_cards'],'Seus descartes acabaram.':strings['error_discards'],'Por naipe':V('k_suit'),'Por valor':V('k_rank'),'Blind vencido!':V('b_cash_out'),'Vencido':strings['defeated'],'A selecionar':V('b_select'),'Em seguida':V('b_next_round_1'),'Você venceu!':V('ph_you_win'),'Fim da tentativa':V('ph_game_over'),'Pausa':strings.get('k_paused',V('b_options')),'ligado':strings['on'],'desligado':strings['off'],'Próximo Blind':V('b_next_round_1')+' '+V('b_next_round_2'),'Escolha seu Blind':V('ph_choose_blind_1')+' '+V('ph_choose_blind_2'),'A confirmar':'A: '+V('b_select'),'L Jogar mão':'L '+V('b_play_hand'),'R Descartar':'R '+V('b_discard'),'Z Descrição':'Z '+strings['inspect'],'A Ir para a loja':'A '+strings['shop'],'A nova tentativa':'A '+V('b_new_run'),'B menu principal':'B '+V('b_back'),'A/B/Z: voltar':'A/B/Z: '+V('b_back'),'Esquerda/direita: outra carta':'D-PAD < / >','Estas fichas são somadas quando a carta pontua na mão jogada.':strings['card_chips']}
 formats={'Curingas %d/5':V('b_jokers')+' %d/5','Ante %d/8':V('k_ante')+' %d/8','Rodada %d':strings['round']+' %d','Ante %d de 8  |  $$%d':V('k_ante')+' %d/8 | $$%d','Recompensa: $$%d':V('ph_blind_reward')+' $$%d','Mãos restantes: $$%d':V('k_hud_hands')+': $$%d','Juros: $$%d':strings['interest']+': $$%d','Dinheiro: $$%d':V('k_money')+': $$%d','Refazer: $$%d':V('k_reroll')+': $$%d','Coleção de curingas  |  %d/32':V('b_collection')+' | %d/32','%s de %s':'%s | %s','%s  |  Preço: $$%d':'%s | '+strings['price']+': $$%d','Progresso desta sessão%s':strings['saved']+'%s','%lu / 200 mãos':'%lu / 200','A/Z descrição  |  L/R página  |  B voltar':'A/Z: '+strings['inspect']+' | L/R | B: '+V('b_back'),'A jogar  |  START controles':'A: '+V('b_play_hand')+' | START: '+strings['controls'],'L vender  |  A+mover ordenar':'L: '+V('b_sell')+' | A: '+strings['reorder'],'A comprar  |  R refazer  |  Z descrição':'A: '+V('b_buy')+' | R: '+V('k_reroll')+' | Z: '+strings['inspect'],'Ante %d  |  %d blinds vencidos':V('k_ante')+' %d | '+V('b_blinds')+' %d'}
 for u64 in ['%lu','%llu']:
  formats['X'+u64+' Multi']='X'+u64+' '+V('k_mult');formats['+'+u64+' Multi']='+'+u64+' '+V('k_mult');formats['+'+u64+' fichas']='+'+u64+' '+strings['chips'];formats['+'+u64+' pontos']='+'+u64+' '+V('k_lower_score');formats['Melhor mão: '+u64]=V('k_best_hand')+': '+u64
 formats['+%d fichas']='+%d '+strings['chips']
 strings.update(aliases);strings.update(formats)
 strings={k:re.sub(r'(?<!\$)\$(?!\$)','$$',clean(v)) for k,v in strings.items()}
 entries=sorted((hashkey(k),k,v) for k,v in strings.items());assert len({x[0] for x in entries})==len(entries)
 blob=bytearray();indexes=[]
 for h,k,v in entries:indexes.append((h,len(blob)));blob.extend(v.encode()+b'\0')
 dest=FS/'lang';dest.mkdir(exist_ok=True);(dest/f'{code}.bin').write_bytes(struct.pack('>4sHHI',b'LOC3',len(entries),0,len(blob))+b''.join(struct.pack('>II',*x) for x in indexes)+blob)
 required=set(''.join(v for k,v in strings.items() if k in EXTRA or k in aliases or k in formats or k.startswith(('item.','enh.','seal.','edition.','voucher.','pack.','joker.','boss.','blind.','planet.','hand.','suit.','rank.'))))
 # Every UI dictionary key referenced by C, including conditional expressions.
 src=' '.join(x.read_text() for x in (ROOT/'src').iterdir() if x.suffix in ('.c','.inc'))
 for span in re.findall(r'\bL\(([^)]*)\)',src):
  for key in re.findall(r'"([^"]+)"',span):required.update(strings.get(key,''))
 for key in ['k_plus_tarot','k_plus_planet','k_again_ex','k_nope_ex','k_not_allowed_ex','k_choose','b_full_deck','b_deck','b_stat_consumables','b_vouchers','k_voucher','b_booster_packs','b_options','b_continue','b_new_run','b_back','b_poker_hands','b_sort_hand','b_use','b_skip','b_sounds','k_celestial_pack','k_level_up_ex','k_ante','k_round','k_money','k_mult','k_locked','b_select']:required.update(strings.get(key,''))
 required.update(chr(x) for x in range(32,127) if x!=96);required.add('×');charset=TMP/f'{code}.txt';charset.write_text(''.join(sorted(required)))
 font={'ja':'NotoSansJP-Bold.ttf','ko':'NotoSansKR-Bold.ttf','ru':'NotoSans-Bold.ttf','zh_CN':'NotoSansSC-Bold.ttf','zh_TW':'NotoSansTC-Bold.ttf'}.get(code,'m6x11plus.ttf')
 for scale in [1,2]:
  stage=TMP/f'{code}_{scale}';stage.mkdir(exist_ok=True);out=FS/'fonts'/f'{code}_{scale}';out.mkdir(parents=True,exist_ok=True)
  # Monochrome RDRAM font atlases have a 32-row TMEM limit with a TLUT.
  # Keep Noto glyphs at <=28 pixels in the 640 mode. Latin pixel art uses m6x11.
  for name,size in [('small',11),('body',14),('large',14 if cjk or code=='ru' else 20),('tiny',7 if cjk else 9)]:
   path=stage/(name+'.ttf');shutil.copyfile(PC/'resources/fonts'/font,path)
   jobs.append([str(SDK/'bin/mkfont'),'--size',str(size*scale),'--charset',str(charset),'--monochrome','--no-kerning','--outline','0','--compress','1','-o',str(out),str(path)])
 audit[code]={'font':font,'small_size':11,'body_size':14,'large_size':14 if cjk or code=='ru' else 20,'tiny_size':7 if cjk else 9,'strings':len(strings),'glyphs':len(required),'file_bytes':(dest/f'{code}.bin').stat().st_size}
cs=TMP/'selector.txt';cs.write_text(' '.join(NAMES))
for scale in [1,2]:
 stage=TMP/f'selector_{scale}';stage.mkdir(exist_ok=True);p=stage/'selector.ttf';shutil.copyfile(PC/'resources/fonts/GoNotoCJKCore.ttf',p);dest=FS/'fonts'/f'selector_{scale}';dest.mkdir(exist_ok=True)
 jobs.append([str(SDK/'bin/mkfont'),'--size',str(10*scale),'--charset',str(cs),'--monochrome','--no-kerning','--outline','0','--compress','1','-o',str(dest),str(p)])
def run(cmd):
 p=subprocess.run(cmd,capture_output=True,text=True)
 if p.returncode:raise RuntimeError(p.stderr+p.stdout)
with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(run,jobs))
(ROOT/'languages_manifest.json').write_text(json.dumps(audit,indent=2))
print('Built 15 languages and',len(jobs),'font atlases.')
