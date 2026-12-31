// NIMBUS: drawing. Fonts Jersey 10 (J) and Tiny5 (S); '`' in a string draws a degree sign
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define VW 128
#define VH 64
extern uint8_t fb[1024];
void cls(void);
void clip_on(int x,int y,int w,int h);
void clip_off(void);
void box(int x,int y,int w,int h,int c);
void dot(int x,int y,int c);
void line(int x0,int y0,int x1,int y1,int c);
int  J(const char *s,int x,int y,int c,int k);   // Jersey 10, k = scale; returns x after the text
int  S(const char *s,int x,int y,int c);         // Tiny5
int  Jw(const char *s,int k);
int  Sw(const char *s);
int  Jm(const char *s,int y,int c,int k);
int  Sm(const char *s,int y,int c);
int  Jr(const char *s,int x,int y,int c,int k);
int  Sr(const char *s,int x,int y,int c);
void card(int x,int y,int w,int h,int fill,int c);
void sel1(int x,int y,int w,int h);
int  mono(const char *s,int x,int y,int c,int cur);
void title(const char *s,const char *step);
void sig(int x,int y,int n,int c);
void xbox(int x,int y,int w,int h);    // flips pixels
int  px(int x,int y);
void circ(int cx,int cy,int r,int c);
void disc(int cx,int cy,int r,int c);
void shade(int x,int y,int w,int h,int lvl);   // 0..4
void hline(int x0,int x1,int y,int c);

void frame_border(void);   // the 1-pixel border round the whole screen; everything else stays at least 1 pixel away from it
#ifdef TOUCH_CHECK   // tests only: which drawing put each pixel there, to find things that touch
#include <stdint.h>
extern uint16_t gfx_own[64][128],gfx_clr[64][128];extern char gfx_desc[4096][28];extern int gfx_id,gfx_flipped;
void grp_begin(const char *what);void grp_end(void);
#define GRP_BEGIN(w) grp_begin(w)
#define GRP_END grp_end()
#else
#define GRP_BEGIN(w)
#define GRP_END
#endif
#ifdef GFX_LOG
typedef struct{char k;int x0,y0,x1,y1;char s[40];}gfx_item_t;extern gfx_item_t gfx_log[256];extern int gfx_n;
#endif
