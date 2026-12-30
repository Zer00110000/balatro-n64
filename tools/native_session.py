import ctypes as C, ctypes.util, json,os,re,subprocess,sys,time
from pathlib import Path
from PIL import ImageGrab
ROOT=Path(os.environ.get("BALATRO_WORKSPACE",str(Path(__file__).resolve().parents[2])))
EMU=ROOT/'analysis/emulator-root';OUT=ROOT/'balatro_n64/validation/v040-native';OUT.mkdir(parents=True,exist_ok=True)
SHOTS=ROOT/'balatro_n64/screenshots/v040-native';SHOTS.mkdir(parents=True,exist_ok=True)
env=dict(os.environ);env.update(LD_LIBRARY_PATH=str(EMU/'usr/lib/x86_64-linux-gnu'),DISPLAY='127.0.0.1:88',LIBGL_ALWAYS_SOFTWARE='1',GDK_BACKEND='x11',SDL_VIDEODRIVER='x11',VK_DRIVER_FILES=str(EMU/'usr/share/vulkan/icd.d/lvp_icd.json'))
xlog=open(ROOT/'analysis/xvfb.log','w');xvfb=subprocess.Popen([str(EMU/'usr/bin/Xvfb'),':88','-screen','0','1280x960x24','-ac','-nolisten','unix','-nolisten','local','-listen','tcp'],env=env,stdout=xlog,stderr=xlog)
x=C.CDLL(ctypes.util.find_library('X11'));xt=C.CDLL(ctypes.util.find_library('Xtst'))
x.XOpenDisplay.argtypes=[C.c_char_p];x.XOpenDisplay.restype=C.c_void_p
x.XStringToKeysym.argtypes=[C.c_char_p];x.XStringToKeysym.restype=C.c_ulong
x.XKeysymToKeycode.argtypes=[C.c_void_p,C.c_ulong];x.XKeysymToKeycode.restype=C.c_uint
x.XFlush.argtypes=[C.c_void_p];x.XDefaultRootWindow.argtypes=[C.c_void_p];x.XDefaultRootWindow.restype=C.c_ulong
xt.XTestFakeKeyEvent.argtypes=[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
d=None
for _ in range(100):
 d=x.XOpenDisplay(env['DISPLAY'].encode())
 if d:break
 time.sleep(.03)
assert d,'X server unavailable'
keys=['Escape', 'F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8', 'F9', 'F10', 'F11', 'F12', 'ScrollLock', 'Pause', 'Tilde', 'Num0', 'Num1', 'Num2', 'Num3', 'Num4', 'Num5', 'Num6', 'Num7', 'Num8', 'Num9', 'Dash', 'Equal', 'Backspace', 'Insert', 'Delete', 'Home', 'End', 'PageUp', 'PageDown', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'LeftBracket', 'RightBracket', 'Backslash', 'Semicolon', 'Apostrophe', 'Comma', 'Period', 'Slash', 'Keypad0', 'Keypad1', 'Keypad2', 'Keypad3', 'Keypad4', 'Keypad5', 'Keypad6', 'Keypad7', 'Keypad8', 'Keypad9', 'Add', 'Subtract', 'Multiply', 'Divide', 'Enter', 'Up', 'Down', 'Left', 'Right', 'Tab', 'Return', 'Spacebar', 'LeftControl', 'RightControl', 'LeftAlt', 'RightAlt', 'LeftShift', 'RightShift', 'LeftSuper', 'RightSuper', 'Menu']
bind={'A':'X','B':'Z','L':'A','R':'S','Z':'C','Start':'Return','C-Up':'I','C-Down':'K','C-Left':'J','C-Right':'L','Up':'Up','Down':'Down','Left':'Left','Right':'Right'}
masks={'X':1,'Z':2,'A':4,'S':8,'C':16,'Return':32,'I':64,'K':128,'J':256,'L':512,'Up':1024,'Down':2048,'Left':4096,'Right':8192}
virtual={'A':'South','B':'West','L':'L-Bumper','R':'R-Bumper','Z':'R-Trigger','Start':'Start','C-Up':'R-Up','C-Down':'R-Down','C-Left':'R-Left','C-Right':'R-Right','Up':'Pad.Up','Down':'Pad.Down','Left':'Pad.Left','Right':'Pad.Right'}
settings=ROOT/'analysis/ares-settings.bml';settings.write_text('')
saves=ROOT/'analysis/saves';saves.mkdir(exist_ok=True)
params={'Paths/Screenshots':str(SHOTS)+'/', 'Hotkey/CaptureScreenshot':'0x1/0/'+str(keys.index('F12'))+';;', 'General/HomebrewMode':'true','General/AutoSaveMemory':'true','General/NoFilePrompt':'true','Nintendo64/ExpansionPak':'false','Input/Driver':'SDL','Input/Defocus':'Allow','Audio/Driver':'None','Audio/Blocking':'false','Video/Driver':'OpenGL 3.2','Video/Blocking':'false','Video/FixedScale':'1','Video/Quality':'SD','Video/WindowWidth':'800','Video/WindowHeight':'650','Paths/Saves':str(saves)+'/'}
for n,k in bind.items():
 v=f'0x1/0/{keys.index(k)};;';params['Nintendo64/Input/Controller.Port.1/Gamepad/'+n]=v
app=None;logpath=ROOT/'analysis/ares-runtime.log';counter=0

def launch(rom):
 global app,log,counter
 counter+=1;log=open(logpath,'w');args=['stdbuf','-o0','-e0',str(EMU/'usr/libexec/ares/ares-simd'),'--settings-file',str(settings),'--no-file-prompt']
 for k,v in params.items():args+=['--setting',k+'='+v]
 args+=[str((ROOT/rom).resolve())];app=subprocess.Popen(args,env=env,stdout=log,stderr=log)
 t=time.monotonic()
 while time.monotonic()-t<35:
  txt=readlog()
  if 'Art and fonts loaded' in txt:
   time.sleep(.6);return txt[-350:]
  if app.poll() is not None:raise RuntimeError(txt[-3000:])
  time.sleep(.05)
 raise RuntimeError('Boot timeout\n'+readlog()[-3500:])
def readlog():
 return logpath.read_text(errors='replace') if logpath.exists() else ''
def key(k):
 code=x.XKeysymToKeycode(d,x.XStringToKeysym(k.encode()));start=len(readlog());mask=masks[k]
 xt.XTestFakeKeyEvent(d,code,1,0);x.XFlush(d)
 pressed=False;t=time.monotonic()
 while time.monotonic()-t<6:
  fresh=readlog()[start:]
  if any(int(v)&mask for v in re.findall(r'INPUT pressed=(\d+)',fresh)):pressed=True;break
  if 'ASSERTION FAILED' in fresh or 'Exception' in fresh:break
  time.sleep(.025)
 xt.XTestFakeKeyEvent(d,code,0,0);x.XFlush(d)
 if not pressed:raise RuntimeError(f'Key {k} not acknowledged: '+readlog()[-1200:])
 t=time.monotonic()
 while time.monotonic()-t<6:
  if any(int(v)&mask for v in re.findall(r'released=(\d+)',readlog()[start:])):break
  time.sleep(.025)
 else:raise RuntimeError(f'Key {k} release not acknowledged')
 time.sleep(.1)
 return readlog()[start:][-900:]
def expect(stage,timeout=20):
 t=time.monotonic()
 while time.monotonic()-t<timeout:
  nums=re.findall(r'Screen=(\d+)',readlog());current=int(nums[-1]) if nums else 0
  if current==stage:return current
  time.sleep(.05)
 raise RuntimeError('Stage timeout '+str(stage)+'\n'+readlog()[-2000:])
class Data(C.Union):_fields_=[('b',C.c_char*20),('s',C.c_short*10),('l',C.c_long*5)]
class Client(C.Structure):_fields_=[('type',C.c_int),('serial',C.c_ulong),('send_event',C.c_int),('display',C.c_void_p),('window',C.c_ulong),('message_type',C.c_ulong),('format',C.c_int),('data',Data)]
class Event(C.Union):_fields_=[('client',Client),('pad',C.c_long*24)]
x.XInternAtom.argtypes=[C.c_void_p,C.c_char_p,C.c_int];x.XInternAtom.restype=C.c_ulong
x.XQueryTree.argtypes=[C.c_void_p,C.c_ulong,C.POINTER(C.c_ulong),C.POINTER(C.c_ulong),C.POINTER(C.POINTER(C.c_ulong)),C.POINTER(C.c_uint)]
x.XSendEvent.argtypes=[C.c_void_p,C.c_ulong,C.c_int,C.c_long,C.POINTER(Event)]
x.XFree.argtypes=[C.c_void_p]
def closeapp():
 if not app or app.poll() is not None:return
 root=x.XDefaultRootWindow(d);r=C.c_ulong();p=C.c_ulong();children=C.POINTER(C.c_ulong)();n=C.c_uint()
 x.XQueryTree(d,root,C.byref(r),C.byref(p),C.byref(children),C.byref(n))
 for i in range(n.value):
  e=Event();e.client.type=33;e.client.display=d;e.client.window=children[i];e.client.message_type=x.XInternAtom(d,b'WM_PROTOCOLS',0);e.client.format=32;e.client.data.l[0]=x.XInternAtom(d,b'WM_DELETE_WINDOW',0)
  x.XSendEvent(d,children[i],0,0,C.byref(e))
 x.XFree(children);x.XFlush(d)
 try:app.wait(timeout=6)
 except subprocess.TimeoutExpired:app.terminate();app.wait(timeout=3)
 log.flush()
print(json.dumps({'ready':True,'boot':launch(sys.argv[1] if len(sys.argv)>1 else 'balatro_n64/Balatro_N64_v0.4.0.z64')}),flush=True)
for line in sys.stdin:
 try:
  req=json.loads(line);result=[]
  for action in req.get('actions',[]):
   if isinstance(action,str):result.append(key(action))
   elif 'wait' in action:time.sleep(min(40,action['wait']));result.append('waited')
   elif 'expect' in action:result.append(expect(action['expect'],action.get('timeout',20)))
   elif 'capture' in action:
    code=x.XKeysymToKeycode(d,x.XStringToKeysym(b'F12'));xt.XTestFakeKeyEvent(d,code,1,0);x.XFlush(d);time.sleep(.15);xt.XTestFakeKeyEvent(d,code,0,0);x.XFlush(d);time.sleep(.7);
    if isinstance(action['capture'],str):
     import shutil
     newest=max(SHOTS.rglob('*.png'),key=lambda p:p.stat().st_mtime)
     shutil.copy2(newest,SHOTS/(action['capture']+'.png'))
    result.append('captured')
   elif 'shot' in action:
    path=SHOTS/(action['shot']+'.png');ImageGrab.grab(xdisplay=env['DISPLAY']).save(path);result.append(str(path))
   elif 'log' in action:result.append(readlog()[-action['log']:])
   elif 'archive' in action:(OUT/(action['archive']+'.log')).write_text(readlog());result.append('archived')
   elif 'close' in action:closeapp();result.append('closed')
   elif 'launch' in action:result.append(launch(action['launch']))
  print(json.dumps({'ok':True,'results':result},ensure_ascii=False),flush=True)
  if req.get('quit'):break
 except Exception as e:print(json.dumps({'ok':False,'error':str(e)},ensure_ascii=False),flush=True)
closeapp();xvfb.terminate()
