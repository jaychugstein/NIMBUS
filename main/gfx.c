// NIMBUS: drawing (from Lucky Little Lottery's gfx.c, plus a degree sign, circles and shading)
#include "gfx.h"
#include "fonts.h"
#ifdef GFX_LOG
#include <stdio.h>
#endif
#include <string.h>
#include <stdlib.h>
uint8_t fb[1024];
#ifdef TOUCH_CHECK
#include <stdio.h>
uint16_t gfx_own[64][128],gfx_clr[64][128];char gfx_desc[4096][28];int gfx_id,gfx_flipped;static int depth;static uint16_t cur;
void grp_begin(const char *what){if(depth++==0){cur=(uint16_t)(++gfx_id&4095);if(!cur)cur=(uint16_t)(++gfx_id&4095);snprintf(gfx_desc[cur],28,"%s",what?what:"?");}}
void grp_end(void){if(depth>0)depth--;}
#define B(w) grp_begin(w)
#define E grp_end()
#else
#define B(w)
#define E
#endif
void cls(void){memset(fb,0,sizeof fb);
#ifdef TOUCH_CHECK
    memset(gfx_own,0,sizeof gfx_own);memset(gfx_clr,0,sizeof gfx_clr);gfx_id=0;depth=0;gfx_flipped=0;
#endif
}
static int cx0=0,cy0=0,cx1=VW,cy1=VH;   // drawing is kept inside this box (the slot reels use it)
void clip_on(int x,int y,int w,int h){cx0=x<0?0:x;cy0=y<0?0:y;cx1=x+w>VW?VW:x+w;cy1=y+h>VH?VH:y+h;}
void clip_off(void){cx0=0;cy0=0;cx1=VW;cy1=VH;}
void dot(int x,int y,int c){if(x<cx0||y<cy0||x>=cx1||y>=cy1)return;uint8_t *p=&fb[(y>>3)*128+x],m=1<<(y&7);if(c)*p|=m;else *p&=~m;
#ifdef TOUCH_CHECK
    B("dot");if(c){gfx_own[y][x]=cur;gfx_clr[y][x]=0;}else{gfx_own[y][x]=0;gfx_clr[y][x]=cur;}E;
#endif
}
void box(int x,int y,int w,int h,int c){B("box");for(int j=0;j<h;j++)for(int i=0;i<w;i++)dot(x+i,y+j,c);E;}
void line(int x0,int y0,int x1,int y1,int c){B("line");int dx=abs(x1-x0),dy=-abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,e=dx+dy;
    for(;;){dot(x0,y0,c);if(x0==x1&&y0==y1)break;int q=2*e;if(q>=dy){e+=dy;x0+=sx;}if(q<=dx){e+=dx;y0+=sy;}}E;}
#ifdef GFX_LOG   // tests only: remember where every piece of text and every box went, to check nothing touches
gfx_item_t gfx_log[256];int gfx_n;
static void logit(char k,int x0,int y0,int x1,int y1,const char *s){if(gfx_n<256){gfx_item_t *e=&gfx_log[gfx_n++];e->k=k;e->x0=x0;e->y0=y0;e->x1=x1;e->y1=y1;snprintf(e->s,sizeof e->s,"%s",s?s:"");}}
#endif
static int put_(const uint16_t *cols,const uint16_t *off,const uint8_t *w,const char *s,int x,int y,int c,int k);
static int put(const uint16_t *cols,const uint16_t *off,const uint8_t *w,const char *s,int x,int y,int c,int k){
#ifdef TOUCH_CHECK
    char d[28];snprintf(d,28,"\"%s\"",s);B(d);int r=put_(cols,off,w,s,x,y,c,k);E;return r;
#else
    return put_(cols,off,w,s,x,y,c,k);
#endif
}
static int put_(const uint16_t *cols,const uint16_t *off,const uint8_t *w,const char *s,int x,int y,int c,int k){
#ifdef GFX_LOG
    const char *s0=s;int mx0=999,my0=999,mx1=-999,my1=-999;
    for(const char *p=s;*p;p++){int ch=(unsigned char)*p-32;if(ch<0||ch>=96)continue;int xx=x;for(const char *q=s;q<p;q++){int c2=(unsigned char)*q-32;if(c2>=0&&c2<96)xx+=w[c2]*k;}
        for(int i=0;i<w[ch];i++){uint16_t b=cols[off[ch]+i];for(int j=0;b>>j;j++)if(b>>j&1){int px=xx+i*k,py=y+j*k;if(px<mx0)mx0=px;if(py<my0)my0=py;if(px+k-1>mx1)mx1=px+k-1;if(py+k-1>my1)my1=py+k-1;}}}
    if(mx1>=0)logit('t',mx0,my0,mx1,my1,s0);
#endif
    for(;*s;s++){int ch=(unsigned char)*s-32;if(ch<0||ch>=96)continue;
        if(*s=='`'){int r=w==FS_W?3:4;int ox=x,oy=y;   // the degree sign
            for(int i=0;i<r;i++)for(int j=0;j<r;j++){bool edge=i==0||j==0||i==r-1||j==r-1;bool corner=(i==0||i==r-1)&&(j==0||j==r-1);if(edge&&!(corner&&r>3))box(ox+i*k,oy+j*k,k,k,c);}
            x+=(r+1)*k;continue;}
        for(int i=0;i<w[ch];i++){uint16_t b=cols[off[ch]+i];for(int j=0;b>>j;j++)if(b>>j&1)box(x+i*k,y+j*k,k,k,c);}
        x+=w[ch]*k;}
    return x;
}
static int wid(const uint8_t *w,const char *s){int n=0;for(;*s;s++){int ch=(unsigned char)*s-32;if(*s=='`'){n+=w==FS_W?4:5;continue;}if(ch>=0&&ch<96)n+=w[ch];}return n;}
int J(const char *s,int x,int y,int c,int k){return put(FJ_COLS,FJ_OFF,FJ_W,s,x,y,c,k?k:1);}
int S(const char *s,int x,int y,int c){return put(FS_COLS,FS_OFF,FS_W,s,x,y,c,1);}
int Jw(const char *s,int k){return (wid(FJ_W,s)-1)*(k?k:1);}
int Sw(const char *s){return wid(FS_W,s)-1;}
int Jm(const char *s,int y,int c,int k){return J(s,(VW-Jw(s,k)+1)/2,y,c,k);}   // rounds halves up, like the preview
int Sm(const char *s,int y,int c){return S(s,(VW-Sw(s)+1)/2,y,c);}
int Jr(const char *s,int x,int y,int c,int k){return J(s,x-Jw(s,k),y,c,k);}
int Sr(const char *s,int x,int y,int c){return S(s,x-Sw(s),y,c);}
void card(int x,int y,int w,int h,int fill,int c){B(fill?"bar":"card");
#ifdef GFX_LOG
    logit(fill?'f':'c',x,y,x+w-1,y+h-1,NULL);
#endif
    if(fill){box(x+2,y,w-4,h,c);box(x+1,y+1,w-2,h-2,c);box(x,y+2,w,h-4,c);E;return;}
    box(x+2,y,w-4,1,c);box(x+2,y+h-1,w-4,1,c);box(x,y+2,1,h-4,c);box(x+w-1,y+2,1,h-4,c);
    dot(x+1,y+1,c);dot(x+w-2,y+1,c);dot(x+1,y+h-2,c);dot(x+w-2,y+h-2,c);E;
}
void sel1(int x,int y,int w,int h){card(x,y,w,h,1,1);}
int mono(const char *s,int x,int y,int c,int cur){B("mono");
    int n=strlen(s);char q[2]={0,0};
    for(int i=0;i<n;i++){int cx=x+i*6+(i>>2)*3;q[0]=s[i];int w=Sw(q);
        if(i==cur){box(cx-1,y-2,7,9,c);S(q,cx+((5-w)>>1),y,1-c);}else S(q,cx+((5-w)>>1),y,c);}
    E;return n?x+n*6+((n-1)>>2)*3:x;   // nothing typed yet: the cursor starts where the text would
}
// a screen's heading: small capitals at the top, a line under it, as on the weather pages
void title(const char *s,const char *step){char u[48];int i=0;for(;s[i]&&i<47;i++)u[i]=(s[i]>='a'&&s[i]<='z')?s[i]-32:s[i];u[i]=0;
    int sw=step&&*step?Sw(step)+8:0;
    S(u,4,3,1);if(sw)Sr(step,124,3,1);(void)sw;hline(3,124,10,1);}
void sig(int x,int y,int n,int c){
#ifdef GFX_LOG
    logit('g',x,y+1,x+10,y+5,"bars");
#endif
B("bars");for(int i=0;i<4;i++){int h=2+i;if(i<n)box(x+i*3,y+5-h,2,h,c);else box(x+i*3,y+4,2,1,c);}E;}

void xbox(int x,int y,int w,int h){
#ifdef TOUCH_CHECK
    gfx_flipped=1;
#endif
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){int px=x+i,py=y+j;if(px<cx0||py<cy0||px>=cx1||py>=cy1)continue;fb[(py>>3)*128+px]^=1<<(py&7);}}
int px(int x,int y){if(x<0||y<0||x>=VW||y>=VH)return 0;return fb[(y>>3)*128+x]>>(y&7)&1;}
void circ(int cx,int cy,int r,int c){B("circle");for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){int d=x*x+y*y;if(d<=r*r+r&&d>=r*r-r)dot(cx+x,cy+y,c);}E;}
void disc(int cx,int cy,int r,int c){B("disc");for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)if(x*x+y*y<=r*r+r)dot(cx+x,cy+y,c);E;}
// shade: 0 empty .. 4 full, an ordered 2x2 pattern that stays put on the screen
void shade(int x,int y,int w,int h,int lvl){static const uint8_t Bt[4]={0,2,3,1};B("shade");for(int j=0;j<h;j++)for(int i=0;i<w;i++){int X=x+i,Y=y+j;if(Bt[(X&1)+(Y&1)*2]<lvl)dot(X,Y,1);}E;}
void hline(int x0,int x1,int y,int c){B("hline");if(x0>x1){int t=x0;x0=x1;x1=t;}for(int x=x0;x<=x1;x++)dot(x,y,c);E;}

// the border round the whole screen
void frame_border(void){B("border");clip_off();hline(0,VW-1,0,1);hline(0,VW-1,VH-1,1);for(int y=1;y<VH-1;y++){dot(0,y,1);dot(VW-1,y,1);}E;}
