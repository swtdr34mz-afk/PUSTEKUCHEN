"""New parts of the front into the pictures that are there: left.png and right.png (front.py ... panel X Y W H NAME), the ENSEMBLE's mixer, the
faders' caps.   python3 parts.py RENDERDIR ../../res/gui"""
import os, sys, numpy as np
from PIL import Image, ImageDraw
src,out=sys.argv[1:3]; K=2; X0,Y0,WW,HH=50,44,1400,576; p=Image.open(f'{out}/panel.jpg').convert('RGB'); assert p.size==(3000,1920)
has=lambda n: os.path.exists(f'{src}/{n}.png')      # only what was rendered
for n,x,y in (('left',44,748),('right',1180,700)):
    if has(n): p.paste(Image.open(f'{src}/{n}.png').convert('RGB'),(x*K,y*K))
if has('left') or has('right'): p.save(f'{out}/panel.jpg',quality=92,subsampling=0)
frame=p.crop((X0*K,Y0*K,(X0+WW)*K,(Y0+HH)*K))
m=Image.new('L',(WW*K*2,HH*K*2),0); ImageDraw.Draw(m).rounded_rectangle((2*K*2,2*K*2,(WW-2)*K*2,(HH-2)*K*2),11*K*2,fill=255); m=m.resize((WW*K,HH*K),Image.LANCZOS)
yy=np.arange(HH*K)[:,None]/K; xx=np.arange(WW*K)[None]/K; sh=(1-.60*np.exp(-yy/12))*(1-.50*np.exp(-xx/9))*(1-.35*np.exp(-(WW-xx)/9))*(1-.30*np.exp(-(HH-yy)/8))
if has('mixer'): a=np.asarray(Image.open(f'{src}/mixer.png').convert('RGB')).astype(float); Image.composite(Image.fromarray((a*sh[...,None]).clip(0,255).astype('uint8')),frame,m).save(f'{out}/mixer.jpg',quality=90,subsampling=0)
s=Image.new('RGBA',(3*260,260))
for k in range(3 if has('cap0') else 0):
    c=np.asarray(Image.open(f'{src}/cap{k}.png').convert('RGBA')).astype(float); h,w=c.shape[:2]; r=np.hypot(np.arange(w)[None]-w/2+.5,np.arange(h)[:,None]-h/2+.5)/(w/2); al=c[...,3]; al=np.where(al>=235,al,np.clip((al-5)*1.02,0,255)*np.clip((.99-r)/.22,0,1))
    c[...,3]=al; c[...,:3]*=(al>8)[...,None]; s.paste(Image.fromarray(c.astype('uint8'),'RGBA'),(k*260,0))
if has('cap0'): s.save(f'{out}/caps.png')
for n in ('deep','alto','solo','bass','calto','oboe','cor','bassoon'):
    if has('hero_'+n): Image.open(f'{src}/hero_{n}.png').convert('RGB').save(f'{out}/hero_{n}.jpg',quality=92,subsampling=0)      # winds.py ... hero
