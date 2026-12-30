"""Offline adaptation of the two shaders in the supplied PC resources.

Only scalar fields are baked. Native code supplies the gameplay palette.
The last part of each bank blends into its beginning to make a continuous loop.
"""
import numpy as np

def field(scene, time, width=320, height=240):
    x,y=np.meshgrid((np.arange(width)+.5)*320/width,(np.arange(height)+.5)*240/height)
    pixel=400/700
    x=(np.floor(x/pixel)*pixel-160)/400
    y=(np.floor(y/pixel)*pixel-120)/400
    if scene=='menu':
        r=np.hypot(x,y);speed=time*.4
        angle=np.arctan2(y,x)+(2.2+.4*min(6,speed))*r-1-speed*.05-min(6,speed)*speed*.02
        speed=time*2.4+1033
    else:
        x=x-.12;r=np.hypot(x,y);angle=np.arctan2(y,x)+302.2-10
        speed=time*2
    x=r*np.cos(angle)*30;y=r*np.sin(angle)*30
    a,b=x+y,x+y
    for _ in range(5):
        v=np.sin(np.maximum(x,y));a,b=a+v+x,b+v+y
        x,y=x+.5*np.cos(5.1123314+.353*b+speed*.131121),y+.5*np.sin(a-.113*speed)
        q=np.cos(x+y)-np.sin(x*.711-y);x,y=x-q,y-q
    if scene=='menu':
        smoke=np.clip(1.5+np.hypot(x,y)*.12-.17*min(10,time*1.2-4),-2,2)
        return np.where(smoke<.2,(smoke-.2)*.6+.2,smoke)
    return np.hypot(x,y)*.035

def bank(scene, seconds=8, fps=20):
    lo,hi=(-.05,2.) if scene=='menu' else (0.,2.)
    out=bytearray()
    for frame in range(seconds*fps):
        t=frame/fps
        a=field(scene,20+t)
        if t>seconds-1.5:
            k=(t-(seconds-1.5))/1.5;k=k*k*(3-2*k)
            a=a*(1-k)+field(scene,20+t-seconds)*k
        q=np.rint((np.clip(a,lo,hi)-lo)/(hi-lo)*255).astype(np.uint8)
        out.extend(q.tobytes())
    return bytes(out)

def menu_palette():
    v=np.linspace(-.05,2,256)
    a=np.maximum(0,1-2*np.abs(1-v));b=np.maximum(0,1-2*v);c=1-np.minimum(1,a+b)
    rgb=a[:,None]*np.array([254,95,85])/255+b[:,None]*np.array([0,157,255])/255+c[:,None]*.6*np.array([79,99,103])/255
    flash=np.maximum(0,np.maximum(a,b)*5-4.4)
    rgb=np.clip(rgb*(1-flash[:,None])+flash[:,None],0,1)
    q=np.rint(rgb*31).astype(np.uint16)
    return ((q[:,0]<<11)|(q[:,1]<<6)|(q[:,2]<<1)|1).astype('>u2').tobytes()
