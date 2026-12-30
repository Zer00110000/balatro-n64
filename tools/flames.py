"""Sample supplied PC flame.fs into small RGBA sprites for the N64 RDP.

The original shader's five iterations, masking and two-colour ramp are retained;
three intensity levels and sixteen temporal samples replace per-pixel GLSL.
"""
import numpy as np
from PIL import Image


def frame(time, amount, colour, identity):
    height, width = 40, 32
    yy, xx = np.mgrid[:height, :width]
    uv = np.stack(((xx+.5)/width-.5, (yy+.5)/height-.5), axis=-1)
    floored = np.floor(uv*60)/60
    c = floored + floored*.01*(np.sin(-1.123*floored[...,0]+.2*time)*np.cos(5.3332*floored[...,1]+.931*time))[...,None]
    up = np.array([0, (4*time)%10000-5000+(1.781*identity)%1000])
    scale = 7.5+3/(2+2*amount)
    sv = c*scale+up
    speed = (20.781*identity)%100+np.sin(time+identity)*np.cos(.151*time+identity)
    sv2 = np.zeros_like(sv)
    for i in range(5):
        length = np.linalg.norm(sv,axis=-1)
        sv2 += sv+.05*sv2[...,::-1]+(.3*(np.cos(length*.411)+.3344*np.sin(length)-.23*np.cos(length)))[...,None]
        sv += .5*np.stack((np.cos(np.cos(sv2[...,1])+speed*.0812)*np.sin(3.22+sv2[...,0]-speed*.1531),
                          np.sin(-sv2[...,0]*1.21222+.113785*speed)*np.cos(sv2[...,1]*.91213-.13582*speed)),axis=-1)
    smoke = np.maximum(0,(np.linalg.norm((sv-up)/scale*5,axis=-1)+.1*(np.linalg.norm(c,axis=-1)-.5))*(2/(2+amount*.2)))
    smoke += max(0,2-.3*amount)*np.maximum(0,2*(c[...,1]-.5)**2)
    smoke += np.where(np.abs(uv[...,0])>.4,10*(np.abs(uv[...,0])-.4),0)
    distance = np.linalg.norm((uv-np.array([0,.1]))*np.array([.19,1]),axis=-1)
    smoke += np.where((distance<min(.1,amount*.5)) & (smoke>1), min(8.5,amount*10)*(distance-.1),0)
    base = np.array(colour)/255
    accent = np.clip((base*.5+np.array([1,.8,.2])*.5+.1)**2,.1,1)
    top = np.maximum(0,.12-uv[...,1])[...,None]
    rgb = np.broadcast_to(base,(height,width,3)).copy()*(1-.5*top)+2.5*top*accent
    rgb += rgb*(-2+.5*amount*smoke[...,None])*top
    rgba = np.concatenate((np.clip(rgb,0,1), (smoke<=1)[...,None]),axis=-1)
    return Image.fromarray(np.uint8(rgba*255),'RGBA')


def atlas(amount, colour, identity):
    img = Image.new('RGBA',(32,40*16))
    for i in range(16):img.paste(frame(8+i/20,amount,colour,identity),(0,i*40))
    return img
