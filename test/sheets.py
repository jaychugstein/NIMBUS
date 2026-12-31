# contact sheets of the test screens: python3 test/sheets.py <dir> <out.png> [name filter]
import sys,glob,os
from PIL import Image,ImageDraw
d,out=sys.argv[1],sys.argv[2];flt=sys.argv[3] if len(sys.argv)>3 else ''
fs=sorted(f for f in glob.glob(d+'/*.pgm') if flt in os.path.basename(f))
S=3;cols=4;W=128*S+12;Hh=64*S+30
sheet=Image.new('RGB',(cols*W,((len(fs)+cols-1)//cols)*Hh),(40,40,48))
dr=ImageDraw.Draw(sheet)
for i,f in enumerate(fs):
    im=Image.open(f).convert('L').resize((128*S,64*S),Image.NEAREST)
    col=Image.merge('RGB',[im.point(lambda v:v*196//255),im.point(lambda v:v*228//255),im.point(lambda v:v*252//255)])
    x,y=(i%cols)*W+6,(i//cols)*Hh+4
    sheet.paste(col,(x,y));dr.rectangle([x-1,y-1,x+128*S,y+64*S],outline=(90,90,100))
    led=f[:-4]+'.led'
    if os.path.exists(led):
        b=open(led,'rb').read()
        for k in range(9):
            c=tuple(min(255,v*3) for v in b[k*3:k*3+3]);lx=x+k*14+(20 if k>=6 else 0)
            dr.ellipse([lx,y+64*S+5,lx+10,y+64*S+15],fill=c,outline=(120,120,120))
    dr.text((x+170,y+64*S+5),os.path.basename(f)[:-4],fill=(230,230,230))
sheet.save(out);print(len(fs),'screens')
