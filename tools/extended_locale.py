from content import *
import re
def add_content(strings,loc,cjk,clean,joined):
 desc=loc['descriptions']
 def fmt(item,params):
  text=joined(item['text'],cjk)
  for i,v in enumerate(params,1):text=text.replace(f'#{i}#',str(v))
  return text.strip()
 def entry(group,i,section,key,params=()):
  item=desc[section][key]
  strings[f'{group}.{i}.name']=clean(item['name'])
  strings[f'{group}.{i}.text']=fmt(item,params)
 for i,(key,params) in enumerate(NEW_JOKERS,32):
  entry('joker',i,'Joker','j_'+key,params)
  if i>=62:
   strings[f'joker.{i}.unlock']=joined(desc['Joker']['j_'+key]['unlock'],cjk).replace('#1#',strings['hand.0.name'])
 for i,(key,v) in enumerate(zip(ENH,[[30],[4],[],[2,1,4],[1.5],[50],[3],[1,20,5,20,15]]),1):
  entry('enh',i,'Enhanced','m_'+key,v)
 strings['enh.1.text']='+30 '+strings['chips']
 for i,key in enumerate(ED,1):entry('edition',i,'Edition','e_'+key,[[50],[10],[1.5],[1]][i-1])
 for i,key in enumerate(SEALS,1):entry('seal',i,'Other',key+'_seal',[3])
 for i,key in enumerate(VOUCHERS):entry('voucher',i,'Voucher','v_'+key,[VARS[i]])
 thresholds=[2500,10,5,100,25,25,2500,2500,50,50,10,10,20,12,25,5]
 for n,key in enumerate(VOUCHERS[16:]):
  req=joined(desc['Voucher']['v_'+key]['unlock'],cjk).replace('#1#',str(thresholds[n])).replace('#2#','@VALUE@')
  if key=='liquidation' and 'Resgate' in req:req='Resgate pelo menos 10 cupons em uma partida.'
  strings[f'voucher.{n+16}.unlock']=req
 def e(i):return strings['enh.%d.name'%i]
 def s(i):return strings['suit.%d.name'%i]
 vals=[[],[2,e(8)],[2],[2,e(2)],[2],[2,e(1)],[1,e(3)],[1,e(5)],[1,e(4)],[20],[1,4],[2],[2],[2],[50,'@VALUE@'],[1,e(7)],[1,e(6)],[3,s(2)],[3,s(1)],[3,s(0)],[],[3,s(3)]]
 for i,key in enumerate(TAROT):entry('item',i,'Tarot','c_'+key,vals[i])
 # The N64 swaps the selected pair with R instead of dragging it.
 death=desc['Tarot']['c_death']['text']
 last=clean(death[max(death)]).strip()
 if '(' in last or '（' in last or 'inactive' in death[max(death)]:
  strings['item.13.text']=strings['item.13.text'].removesuffix(last).rstrip()+'   R < >'
 for i,key in enumerate(SPEC,34):entry('item',i,'Spectral','c_'+key,{'familiar':[3],'grim':[2],'incantation':[4],'immolate':[5,20],'cryptid':[2],'ectoplasm':['@VALUE@']}.get(key,[1]))
 for i,k in enumerate(['arcana','celestial','standard','spectral','buffoon'],1):
  strings['pack.%d.name'%i]=strings['k_'+k+'_pack']
 for k,v in list(strings.items()):
  if k.startswith(('joker.','item.','enh.','seal.','edition.','voucher.')):assert not re.search(r'#\d+#',v),(k,v)
