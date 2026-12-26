"""Ghep anh giao dien (ui*_case1.png trong thu muc argv[1]) vao canh kinh lai MINH HOA."""
import os, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
src = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__)); out = os.path.join(here, "..", "images")
F = lambda n: ImageFont.truetype(os.path.join(here, "BarlowCondensed-SemiBold.ttf"), n)
W, H = 1120, 700
ui = lambda i: Image.open(os.path.join(src, f"ui{i}_case1.png")).convert("RGB")
lin = lambda im: (np.asarray(im, float) / 255) ** 2.2

def scene(night):
    k = 2; im = Image.new("RGB", (W*k, H*k)); d = ImageDraw.Draw(im); r = random.Random(4)
    p = lambda pts, c: d.polygon([(x*k, y*k) for x, y in pts], fill=c)
    hz = 300; top, bot = ((5,8,20),(24,28,48)) if night else ((95,150,215),(205,222,236))
    for y in range(hz*k):
        t = y/(hz*k); d.line([(0,y),(W*k,y)], fill=tuple(int(a+(b-a)*t) for a,b in zip(top,bot)))
    x = 0
    while x < W:                                   # day nha xa
        w, h = r.randint(40,95), r.randint(25,120)*(.4+abs(x-W/2)/W*1.6)
        c = r.randint(10,20) if night else r.randint(120,160)
        p([(x,hz),(x,hz-h),(x+w,hz-h),(x+w,hz)], (c,c+2,c+10))
        if night:
            for _ in range(int(h/9)):
                a, b = x+r.randint(4,w-8), hz-r.uniform(5,max(6,h-6)); p([(a,b),(a+5,b),(a+5,b+4),(a,b+4)], (150,120,60))
        x += w
    p([(0,hz),(W,hz),(W,H),(0,H)], (10,15,13) if night else (104,128,84))
    p([(W/2-14,hz),(W/2+14,hz),(W+260,H),(-260,H)], (24,25,29) if night else (122,124,128))
    line = (125,125,115) if night else (238,238,232)
    X = lambda u, y: W/2 + u*(14+(y-hz)/(H-hz)*(W/2+246))
    for u in (-.93,.93): p([(X(u-.012,hz),hz),(X(u+.012,hz),hz),(X(u+.012,H),H),(X(u-.012,H),H)], line)
    for a,b in ((306,312),(320,331),(345,365),(392,430),(475,540)):
        for u in (-.31,.31): p([(X(u-.009,a),a),(X(u+.009,a),a),(X(u+.009,b),b),(X(u-.009,b),b)], line)
    p([(530,322),(534,298),(543,288),(577,288),(586,298),(590,322)], (16,16,20) if night else (165,45,45))
    p([(541,299),(547,291),(573,291),(579,299)], (28,30,38) if night else (45,55,65))
    for a in (532,578): p([(a,303),(a+10,303),(a+10,308),(a,308)], (255,40,30))
    im = im.resize((W,H), Image.LANCZOS)
    if night:                                      # den duong, den hau, den pha
        g = Image.new("RGB",(W,H)); q = ImageDraw.Draw(g)
        for z in (1,.55,.33,.2,.12):
            for s in (-1,1):
                a, b = W/2+s*600*z, hz-250*z; q.ellipse([a-24*z-3,b-10*z-2,a+24*z+3,b+10*z+2], fill=(255,185,95))
        for a in (537,583): q.ellipse([a-6,300,a+6,311], fill=(255,40,30))
        glow = lin(g.filter(ImageFilter.GaussianBlur(16)))*1.6 + lin(g)
        yy, xx = np.mgrid[0:H,0:W]
        beam = np.exp(-((xx-W/2)/330)**2-((yy-450)/110)**2)*(yy>hz)
        L = lin(im)*(1+beam*5)[...,None] + glow
    else: L = lin(im.filter(ImageFilter.GaussianBlur(.6)))
    return L

def place(L, i, gain):
    s = ui(i).resize((400,300), Image.LANCZOS); hud = np.zeros((H,W,3)); x, y = 360, 352
    a = lin(s); hud[y:y+300, x:x+400] = a
    g = lin(Image.fromarray((np.clip(hud,0,1)**(1/2.2)*255).astype("uint8")).filter(ImageFilter.GaussianBlur(7)))
    ghost = np.roll(hud, -4, axis=0)*.12           # bong doi nhe do kinh 2 lop
    im = Image.fromarray((np.clip(L+(hud+g*.35+ghost)*gain,0,1)**(1/2.2)*255).astype("uint8"))
    k = Image.new("L",(W*2,H*2),0); q = ImageDraw.Draw(k)   # vien taplo va tru A
    q.ellipse([-500,1300,W*2+500,1900], fill=255); q.polygon([(0,0),(70,0),(0,700)], fill=255); q.rectangle([0,0,W*2,26], fill=255)
    im.paste((11,11,13), mask=k.resize((W,H), Image.LANCZOS)); return im

night, day = scene(True), scene(False)
names = ["1. TỐI GIẢN", "2. THỂ THAO", "3. ĐẦY ĐỦ"]
RAW = (720, 540); PAD = 40; rowH = H+110
b = Image.new("RGB", (PAD*3+RAW[0]+W, 90+rowH*3), (32,34,38)); d = ImageDraw.Draw(b)
d.text((PAD,22), "Màn hình (chưa lật gương)", font=F(46), fill=(190,195,200))
d.text((PAD*2+RAW[0],22), "Mô phỏng hắt lên kính, ban đêm", font=F(46), fill=(190,195,200))
for i in range(3):
    y = 100+i*rowH
    d.text((PAD,y), names[i], font=F(72), fill="white")
    b.paste(ui(i+1).resize(RAW, Image.LANCZOS), (PAD, y+110)); b.paste(place(night,i+1,1), (PAD*2+RAW[0], y))
b.save(os.path.join(out,"3-lua-chon.png"))
# Do sang uoc tinh: man 300 nit x phan xa 20% = 60 nit. Troi ram: vat trang ~2000 nit. Nang gat: ~10000 nit.
c = Image.new("RGB", (PAD*4+W*3, H+190), (32,34,38)); d = ImageDraw.Draw(c)
for j,(L,g,t) in enumerate(((night,1,"Ban đêm"),(day*.75,60/2000,"Trời râm"),(day,60/10000,"Nắng gắt"))):
    x = PAD+j*(W+PAD); d.text((x,20), t, font=F(64), fill="white"); c.paste(place(L,1,g),(x,110))
d.text((PAD,H+124), "Hình mô phỏng theo ước tính: màn 300 nit, có phim phản xạ khoảng 20%", font=F(44), fill=(190,195,200))
c.save(os.path.join(out,"do-sang.png"))
e = Image.new("RGB", (PAD*3+RAW[0]+W, H+130), (32,34,38)); d = ImageDraw.Draw(e)
d.text((PAD,18), "4. CHỈ ĐƯỜNG", font=F(72), fill="white")
d.text((PAD*2+RAW[0],36), "Mô phỏng hắt lên kính, ban đêm", font=F(46), fill=(190,195,200))
e.paste(ui(4).resize(RAW, Image.LANCZOS), (PAD,110)); e.paste(place(night,4,1), (PAD*2+RAW[0],110))
e.save(os.path.join(out,"chi-duong.png"))
