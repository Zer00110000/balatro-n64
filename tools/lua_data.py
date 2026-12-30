import re,ast
TOKEN=re.compile(r'''\s+|--\[\[.*?\]\]|--[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[A-Za-z_][A-Za-z_0-9]*|-?\d+(?:\.\d+)?|[{}\[\]=,;]''',re.S)
def load(text):
 ts=[];end=0
 for m in TOKEN.finditer(text):
  if text[end:m.start()].strip():raise ValueError(text[end:m.start()][:60])
  end=m.end();v=m.group()
  if not v.isspace() and not v.startswith('--'):ts.append(v)
 i=0
 def take():
  nonlocal i
  t=ts[i];i+=1;return t
 def value():
  nonlocal i
  t=take()
  if t=='return':return value()
  if t=='{':
   d={};n=1
   while ts[i]!='}':
    if ts[i]=='[':take();k=value();assert take()==']';assert take()=='=';v=value()
    elif ts[i+1]=='=':k=take();take();v=value()
    else:k=n;n+=1;v=value()
    d[k]=v
    if ts[i] in (',',';'):take()
   take();return d
  if t.startswith(('"',"'")):return ast.literal_eval(t)
  if t in ('true','false','nil'):return {'true':True,'false':False,'nil':None}[t]
  return float(t) if '.' in t else int(t)
 return value()
