from PIL import Image, ImageDraw, ImageFilter
from math import sin,cos,pi
from pathlib import Path
s=1024
mask=Image.new('L',(s,s));ImageDraw.Draw(mask).rounded_rectangle((100,100,924,924),185,fill=255)
im=Image.new('RGBA',(s,s));im.putalpha(mask.filter(ImageFilter.GaussianBlur(19)).point(lambda x:x*0.28).transform(im.size,Image.Transform.AFFINE,(1,0,0,0,1,-13)))
bg=Image.new('RGBA',im.size);d=ImageDraw.Draw(bg)
for y in range(s):
 t=max(0,min(1,(y-100)/824));d.line((0,y,s,y),fill=(round(40+17*t),round(189-131*t),round(253-33*t)))
bg.putalpha(mask);im.alpha_composite(bg)
overlay=Image.new('RGBA',im.size);d=ImageDraw.Draw(overlay);d.rounded_rectangle((102,101,922,922),183,outline='#ffffff50',width=5)
d.rounded_rectangle((199,234,825,690),74,fill='#142f8970',outline='white',width=39)
d.rounded_rectangle((476,669,548,772),10,fill='white');d.rounded_rectangle((366,747,658,788),20,fill='white')
for i in range(12):
 a=i*pi/6;points=[(round(512+r*cos(a)),round(461+r*sin(a))) for r in (126,155)];d.line(points,fill='#fff6be',width=24)
 for x,y in points:d.ellipse((x-12,y-12,x+12,y+12),fill='#fff6be')
for r in range(94,0,-1):d.ellipse((512-r,461-r,512+r,461+r),fill=(255,239-int(r*.6),120-int(r*.95)))
im.alpha_composite(overlay)
im.save('artwork.png');folder=Path('PanelLight.iconset');folder.mkdir(exist_ok=True)
for n in (16,32,128,256,512):
 for k in (1,2):im.resize((n*k,n*k),Image.Resampling.LANCZOS).save(folder/f'icon_{n}x{n}{"@2x" if k==2 else ""}.png')
