// NIMBUS: the pictures (weather icons), all drawn from shapes as they're needed (nothing here is a copy of anyone's art)
#include "art.h"
#include "gfx.h"
#include "wx.h"
#include <math.h>
#include <string.h>


// ---------------------------------------------------------------- pieces
// the cloud shape: a flat bottom, a small puff on the left, a tall one in the middle and one on the right. s: 4 big, 3 small, 2 tiny
typedef struct{int lx,ly,lr,mx,my,mr,rx,ry,rr,bot;}cshape_t;
static cshape_t cshape(int cx,int cy,int s){cshape_t c;
    if(s>=4){c=(cshape_t){cx-8,cy,5, cx-1,cy-3,7, cx+7,cy-1,6, cy+5};}
    else if(s==3){c=(cshape_t){cx-5,cy,3, cx-1,cy-2,5, cx+4,cy-1,4, cy+3};}
    else{c=(cshape_t){cx-4,cy,2, cx-1,cy-1,4, cx+3,cy,3, cy+2};}
    return c;}
static bool cin2(const cshape_t *c,int x,int y){if(y>c->bot)return false;
    int d;d=(x-c->lx)*(x-c->lx)+(y-c->ly)*(y-c->ly);if(d<=c->lr*c->lr+c->lr)return true;
    d=(x-c->mx)*(x-c->mx)+(y-c->my)*(y-c->my);if(d<=c->mr*c->mr+c->mr)return true;
    d=(x-c->rx)*(x-c->rx)+(y-c->ry)*(y-c->ry);if(d<=c->rr*c->rr+c->rr)return true;
    return x>=c->lx&&x<=c->rx&&y>=c->ly&&y<=c->bot;}
// a cloud: a clean outline, dark inside, or shaded inside for a storm (with a dark ring inside the outline)
static void cloud_lit(int cx,int cy,int s,int shade){
    static const uint8_t B[4]={0,2,3,1};GRP_BEGIN("cloud");cshape_t c=cshape(cx,cy,s);
    for(int y=cy-14;y<=c.bot;y++)for(int x=cx-16;x<=cx+16;x++){
        if(!cin2(&c,x,y))continue;
        bool edge=!cin2(&c,x-1,y)||!cin2(&c,x+1,y)||!cin2(&c,x,y-1)||!cin2(&c,x,y+1);
        bool deep=cin2(&c,x-2,y)&&cin2(&c,x+2,y)&&cin2(&c,x,y-2)&&cin2(&c,x,y+2)&&cin2(&c,x-1,y-1)&&cin2(&c,x+1,y-1)&&cin2(&c,x-1,y+1)&&cin2(&c,x+1,y+1)&&y<=c.bot-2;
        dot(x,y,edge?1:(shade&&deep&&B[(x&1)+(y&1)*2]<shade)?1:0);}
    GRP_END;
}
static bool cloud_near(int cx,int cy,int s,int x,int y){cshape_t c=cshape(cx,cy,s);for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(cin2(&c,x+dx,y+dy))return true;return false;}
static int cloud_bottom(int cy,int s){return s>=4?cy+5:s==3?cy+3:cy+2;}
// a sun: a round disc, a dark ring, then rays that turn slowly, long and short
static void sun2(int cx,int cy,int r,uint32_t t,int rays,int len){
    GRP_BEGIN("sun");disc(cx,cy,r,1);
    float a0=t*0.0004f;
    for(int i=0;i<rays;i++){float a=a0+i*6.2831853f/rays;float c=cosf(a),sn=sinf(a);int l=(i&1)?len-1:len;
        int x0=cx+(int)lroundf(c*(r+3)),y0=cy+(int)lroundf(sn*(r+3)),x1=cx+(int)lroundf(c*(r+2+l)),y1=cy+(int)lroundf(sn*(r+2+l));line(x0,y0,x1,y1,1);}
    GRP_END;
}
// a crescent moon with two little stars that twinkle
static void moon2(int cx,int cy,int r,uint32_t t,bool stars){
    GRP_BEGIN("moon");disc(cx,cy,r,1);disc(cx+r/2+1,cy-r/2,r-1,0);
    if(stars){int tw=(int)(t/600)%4;
        int sx=cx+r+3,sy=cy-r+1;dot(sx,sy,1);if(tw==0){dot(sx-1,sy,1);dot(sx+1,sy,1);dot(sx,sy-1,1);dot(sx,sy+1,1);}
        sx=cx+r+1;sy=cy+r-1;dot(sx,sy,1);if(tw==2){dot(sx-1,sy,1);dot(sx+1,sy,1);dot(sx,sy-1,1);dot(sx,sy+1,1);}}
    GRP_END;
}
static void flake(int x,int y,bool big){dot(x,y,1);dot(x-1,y,1);dot(x+1,y,1);dot(x,y-1,1);dot(x,y+1,1);if(big){dot(x-2,y,1);dot(x+2,y,1);dot(x,y-2,1);dot(x,y+2,1);}}
static void art_icon_(int k,bool day,int cx,int cy,int big,uint32_t t);
void art_icon(int k,bool day,int cx,int cy,int big,uint32_t t){GRP_BEGIN("icon");art_icon_(k,day,cx,cy,big,t);GRP_END;}
// big: about 30 x 24, small: about 21 x 17. Everything inside keeps a clear pixel from everything else.
static void art_icon_(int k,bool day,int cx,int cy,int big,uint32_t t){
    int s=big?4:3;   // cloud size
    if(k==K_CLEAR){if(day)sun2(cx,cy,big?5:3,t,big?12:8,big?4:3);else moon2(cx-(big?2:1),cy,big?7:5,t,true);return;}
    if(k<=K_PARTLY){
        int ox=big?-6:-4,oy=big?-4:-3;
        // the sun or moon peeks out from behind; the cloud covers it with a clear gap
        if(day)sun2(cx+ox,cy+oy,big?4:2,t,big?10:8,big?3:2);else moon2(cx+ox,cy+oy,big?5:3,t,false);
        int ccx=cx+(big?2:2),ccy=cy+(big?3:2),cs=k==K_MOSTLY?(big?3:2):s;
        // clear a ring round the cloud so the sun's rays stop short of it
        for(int y=ccy-15;y<=ccy+7;y++)for(int x=ccx-17;x<=ccx+17;x++)if(cloud_near(ccx,ccy,cs,x,y))dot(x,y,0);
        cloud_lit(ccx,ccy,cs,0);return;
    }
    if(k==K_FOG){int w=big?12:8;for(int i=0;i<4;i++){int o=(int)((t/260+i*3)%5)-2;int y=cy-(big?6:4)+i*(big?4:3);int x0=cx-w+o+(i&1?2:0),x1=cx+w+o-(i&1?0:2);hline(x0,x1,y,1);}return;}
    bool storm=k==K_THUNDER||k==K_HAIL;
    int ccy=cy-(big?4:3);
    cloud_lit(cx,ccy,s,storm?2:0);
    int by=cloud_bottom(ccy,s)+2;          // the first row under the cloud, with a clear row between
    int band=big?7:5;                    // how far rain and snow fall before they start again
    switch(k){
    case K_DRIZZLE:case K_FZDRIZZLE:{int sp=big?6:4;for(int i=0;i<3;i++){int x=cx-sp+i*sp;int y=by+(int)((t/180+i*2)%(band-1));dot(x,y,1);}
        if(k==K_FZDRIZZLE)flake(cx+sp+(big?5:4),by+2,false);break;}
    case K_RAIN:case K_HEAVYRAIN:case K_FZRAIN:{int n=k==K_HEAVYRAIN?4:3;int w=big?15:10;
        for(int i=0;i<n;i++){int x=cx-w/2+i*w/(n-1);int f=(int)((t/90+i*3)%(band-2));line(x,by+f,x-1,by+f+2,1);}
        if(k==K_FZRAIN)flake(cx+w/2+(big?5:4),by+2,false);break;}
    case K_SNOW:case K_HEAVYSNOW:{int n=big?(k==K_HEAVYSNOW?4:3):(k==K_HEAVYSNOW?3:2);int w=big?(k==K_HEAVYSNOW?18:16):(k==K_HEAVYSNOW?12:9);
        for(int i=0;i<n;i++){int x=cx-w/2+(n>1?i*w/(n-1):0);int f=(int)((t/260+i*2)%(band-3));flake(x+((f+i)&1?1:0),by+1+f,big&&i%2==0&&k==K_SNOW);}break;}
    case K_THUNDER:case K_HAIL:{
        if((t/220)%7!=0){int x=cx+(big?1:0);   // a solid zigzag bolt
            if(big){line(x+2,by-1,x-1,by+3,1);line(x+3,by-1,x,by+3,1);line(x-1,by+3,x+3,by+3,1);line(x+3,by+3,x,by+7,1);}
            else{line(x+1,by-1,x-1,by+2,1);line(x-1,by+2,x+1,by+2,1);line(x+1,by+2,x-1,by+4,1);}}
        if(k==K_HAIL){int ph=(int)(t/200)%2;int x=cx-(big?8:6);box(x,by+ph,2,2,1);box(x+(big?16:12),by+1-ph,2,2,1);}break;}
    }
}


// ---------------------------------------------------------------- the title: NIMBUS comes in softly, a line draws out under it, a glint runs across
bool art_title_done(uint32_t t){return t>=TITLE_MS;}
static void title_letters(uint32_t t,int x,int y,int dx,int dy){
    const char *w="NIMBUS";int lx=x;
    for(int i=0;w[i];i++){char c[2]={w[i],0};int t0=250+i*110,d=(int)t-t0;
        if(d>0){int ly;if(d>=420)ly=y;else if(d<300){float f=d/300.f;ly=y-34+(int)lroundf(34*f*f);}else{float f=(d-300)/120.f;ly=y-(int)lroundf(3*sinf(f*3.14159f));}
            J(c,lx+dx,ly+dy,1,2);}
        lx+=Jw(c,2)+1;}
}
void art_title(uint32_t t,bool press){
    // NIMBUS in big letters that stand out from the screen: each letter has a dotted shadow behind it, with a clear line between
    static uint8_t M[64][128],SH[64][128];
    cls();title_letters(t,38,9,0,0);for(int y=0;y<VH;y++)for(int x=0;x<VW;x++)M[y][x]=px(x,y);
    cls();title_letters(t,38,9,2,2);for(int y=0;y<VH;y++)for(int x=0;x<VW;x++)SH[y][x]=px(x,y);
    cls();
    // left: a big sun rises from below the screen and its rays start to turn
    {int cy=20;if(t<700){float f=t/700.f;f=1-(1-f)*(1-f)*(1-f);cy=20+(int)lroundf(52*(1-f));}
        int r=8,len=t<700?2+(int)(t*4/700):6;
        clip_on(2,2,34,VH-4);
        GRP_BEGIN("sun");disc(18,cy,r,1);
        float a0=t*0.0007f;
        for(int i=0;i<12;i++){float a=a0+i*6.2831853f/12;float c=cosf(a),sn=sinf(a);int l=(i&1)?len-2:len;
            int x0=18+(int)lroundf(c*(r+3)),y0=cy+(int)lroundf(sn*(r+3)),x1=18+(int)lroundf(c*(r+2+l)),y1=cy+(int)lroundf(sn*(r+2+l));line(x0,y0,x1,y1,1);}
        if(t>=700){dot(15,cy-4,0);dot(14,cy-3,0);dot(14,cy-2,0);}   // a little shine
        GRP_END;clip_off();}
    // right: NIMBUS, each letter dropping in like a big raindrop, with a little bounce
    GRP_BEGIN("name");
    for(int y=2;y<VH-2;y++)for(int x=38;x<VW-2;x++){
        bool near=false;for(int a=-1;a<=1&&!near;a++)for(int b=-1;b<=1;b++){int yy=y+a,xx=x+b;if(yy>=0&&yy<VH&&xx>=0&&xx<VW&&M[yy][xx]){near=true;break;}}
        if(M[y][x])dot(x,y,1);else if(!near&&SH[y][x])dot(x,y,1);}
    // a glint runs across the letters once
    if(t>=1500&&t<2000){int gx=28+(int)((t-1500)*105/500);for(int yy=9;yy<29;yy++){int sx=gx+(29-yy)/3;if(sx>=38){dot(sx,yy,0);dot(sx+1,yy,0);}}}
    GRP_END;
    // a line grows out from the middle, then what it is, in small letters
    if(t>=1100){int half=t>=1500?60:(int)((t-1100)*60/400);hline(64-half,63+half,39,1);}
    if(t>=1500)Sm("WEATHER FOR YOUR POOM",42,1);
    if(press&&t>=TITLE_MS&&(t/450)%2==0)Sm("PRESS A",53,1);
}
