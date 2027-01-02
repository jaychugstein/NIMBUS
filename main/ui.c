// NIMBUS: the screens, the buttons, the lights and the sounds
#include "ui.h"
#include "plat.h"
#include "gfx.h"
#include "wx.h"
#include "art.h"
#include "places.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>

#define VERSION "1.2.1"
#define MAXP 6
#define REFRESH_MS (15*60*1000)

// ---------------------------------------------------------------- settings (kept in the POOM's memory)
typedef struct {
    uint32_t magic; uint8_t ver;
    uint8_t f, clock24, snd, lights, bright, dim, units_set;
    uint8_t np, cur;
    uint8_t noalerts;   // 1: no weather warnings (sits in what used to be padding, so older saves still load)
    place_t pl[MAXP];
} set_t;
#define MAGIC 0x54534350   // "PCST"
static set_t SV;
static void defaults(void){memset(&SV,0,sizeof SV);SV.magic=MAGIC;SV.ver=1;SV.snd=1;SV.bright=1;SV.dim=1;}
static void save(void){p_save("set",&SV,sizeof SV);}
static bool load(void){set_t t;if(!p_load("set",&t,sizeof t)||t.magic!=MAGIC||t.ver!=1||t.np>MAXP||(t.np&&t.cur>=t.np))return false;
    for(int i=0;i<t.np;i++){t.pl[i].name[sizeof t.pl[i].name-1]=0;t.pl[i].region[sizeof t.pl[i].region-1]=0;t.pl[i].cc[2]=0;}
    SV=t;return true;}

// ---------------------------------------------------------------- the weather for each place
static wx_t W[MAXP];static uint32_t W_at[MAXP];static bool W_have[MAXP],W_old[MAXP];   // W_at: when it was fetched; W_old: from the last time the app was open
static uint32_t W_try[MAXP];static int W_fails[MAXP];
static const wx_t *cw(void){return SV.np&&W_have[SV.cur]?&W[SV.cur]:NULL;}
static void keep_last(void){if(SV.np&&W_have[SV.cur])p_save("wx",&W[SV.cur],sizeof(wx_t));}
// air quality and weather warnings, for each place (only ever fetched while that place is showing)
static aq_t A[MAXP];static uint32_t A_at[MAXP],A_try[MAXP];
static alerts_t AL[MAXP];static uint32_t AL_at[MAXP],AL_try[MAXP];static uint8_t AL_heard[MAXP];   // AL_heard: how many warnings the chime has already told you about
#define AIR_MS (60*60*1000)
#define ALERT_MS (10*60*1000)
static bool alerts_on(int i){return !SV.noalerts&&i<SV.np&&wx_alerts_here(SV.pl[i].cc);}
static void extras_reset(int i){memset(&A[i],0,sizeof A[i]);A_at[i]=A_try[i]=0;memset(&AL[i],0,sizeof AL[i]);AL_at[i]=AL_try[i]=0;AL_heard[i]=0;}

// ---------------------------------------------------------------- screens
enum { S_TITLE, S_JOIN, S_SCAN, S_WIFI, S_KEYS, S_NOWIFI, S_WHERE, S_GROUP, S_SPOT, S_FIND, S_RESULTS, S_AUTO, S_AUTOOK, S_NOFIND,
       S_WX, S_MENU, S_PLACES, S_POPT, S_ABOUT, S_LEAVE, S_FULL, S_SHOW };
enum { P_NOW, P_TODAY, P_HOURS, P_3DAY, P_5DAY, P_ALERT, P_N };
static int scr=S_TITLE,sel,page;static uint32_t now,in_at;   // in_at: when this screen opened
static bool from_menu,first_run,title_saved;
static uint32_t in(void){return now-in_at;}
static const alerts_t *cal(void){return SV.np&&alerts_on(SV.cur)&&AL[SV.cur].ok&&AL[SV.cur].n&&now-AL_at[SV.cur]<3*ALERT_MS+60000?&AL[SV.cur]:NULL;}   // warnings older than half an hour aren't shown
static void say(const char *s);
// after the title: the weather, or on the very first start, setting up
static void after_title(void);
static void go(int s,int i){scr=s;sel=i;in_at=now;}

// ---------------------------------------------------------------- sound: original little noises, one note at a time
typedef struct{int16_t hz,ms;}note_t;static note_t Q[48];static int qn,qi;static uint32_t q_until;
static void play(const note_t *n,int c){if(!SV.snd)return;qn=0;qi=0;for(int i=0;i<c&&i<48;i++)Q[qn++]=n[i];q_until=0;}
static void add(int hz,int ms){if(SV.snd&&qn<48){Q[qn].hz=hz;Q[qn].ms=ms;qn++;}}
static void sound_tick(void){if(qi>=qn){return;}if(now>=q_until){note_t n=Q[qi++];p_tone(n.hz,n.ms);q_until=now+n.ms;if(qi>=qn){qn=qi=0;}}}
static void s_tick(void){static const note_t n[]={{2300,7}};play(n,1);}            // moving through a list: a tiny tick
static void s_pick(void){static const note_t n[]={{1500,26},{2250,34}};play(n,2);}   // picking: a little plip up
static void s_back(void){static const note_t n[]={{1700,24},{1150,34}};play(n,2);}   // going back: plip down
static void s_page(void){static const note_t n[]={{1900,10},{0,18},{2500,12}};play(n,3);}
static void s_ready(void){static const note_t n[]={{988,60},{0,30},{1319,60},{0,20},{1319,140}};play(n,5);}   // the weather came in
static void s_oops(void){static const note_t n[]={{520,90},{0,40},{440,160}};play(n,3);}
static void s_thunder(int strength){qn=qi=0;q_until=0;int total=500+strength*350;for(int t=0;t<total;){int ms=18+p_rand()%30;int hz=55+p_rand()%(70+strength*25);add(hz,ms);t+=ms;if(p_rand()%6==0){add(0,25);t+=25;}}}
static void s_drop(void){static const note_t n[]={{3100,5},{0,12},{2300,6}};play(n,3);}
static void s_whistle(void){qn=qi=0;q_until=0;for(int i=0;i<18;i++){float a=i/17.f;add((int)(950+520*sinf(a*3.14159f)+60*sinf(i*1.7f)),34);}}
static void s_warn(void){static const note_t n[]={{1568,70},{0,50},{1568,70},{0,50},{1047,110},{1319,200}};play(n,6);}   // a new weather warning
static void s_chirp(void){static const note_t n[]={{3300,22},{3900,26},{0,40},{3500,18},{4100,30}};play(n,5);}

// ---------------------------------------------------------------- text helpers
static void upper(char *s){for(;*s;s++)*s=toupper((unsigned char)*s);}
static const char *fit(const char *s,int maxw,bool big){static char b[4][72];static int r;char *o=b[r++&3];
    if((big?Jw(s,1):Sw(s))<=maxw)return s;int n=strlen(s);if(n>64)n=64;
    while(n>0){memcpy(o,s,n);strcpy(o+n,"...");if((big?Jw(o,1):Sw(o))<=maxw)return o;n--;}return "...";}
static void tstr(char *o,float c){snprintf(o,12,"%d`",wx_round(wx_t_show(c,SV.f)));}
static void clock_str(char *o,int min){int h=(min/60)%24,m=min%60;if(SV.clock24)snprintf(o,12,"%d:%02d",h,m);else snprintf(o,12,"%d:%02d %s",(h+11)%12+1,m,h<12?"AM":"PM");}
static void hour_str(char *o,int h){h=((h%24)+24)%24;if(SV.clock24)snprintf(o,8,"%02d",h);else snprintf(o,8,"%d%s",(h+11)%12+1,h<12?"AM":"PM");}
// local time now for this reading: the reading's own time plus however long ago it came in
// The real time there: the web's own clock plus the place's offset from UTC. Until that's known, the reading's own time plus how long ago it came in
// (the weather service gives the start of its 15 minute step, so on its own that can be up to 15 minutes behind)
static int64_t local_secs(const wx_t *w){int64_t u=p_utc();return u>1700000000?u+w->utc_off:0;}
static int local_min(const wx_t *w,int idx){int64_t l=local_secs(w);if(l)return (int)(((l/60)%1440+1440)%1440);uint32_t el=now-W_at[idx];if(W_old[idx])el=0;return (w->h*60+w->mi+(int)(el/60000))%1440;}
static int local_dow(const wx_t *w,int lm){int64_t l=local_secs(w);if(l)return (int)(((l/86400+4)%7+7)%7);return (w->dow+(lm<w->h*60+w->mi?1:0))%7;}   // 1 Jan 1970 was a Thursday
static int32_t utc_min_now(int idx){int64_t u=p_utc();if(u>1700000000)return (int32_t)((u-946684800)/60);return wx_utc_now(&W[idx],(int)((now-W_at[idx])/60000));}   // minutes since 2000
static bool day_now(const wx_t *w,int idx){if(W_old[idx]||now-W_at[idx]<10*60000)return w->is_day;int m=local_min(w,idx);
    if(w->rise[0]<0||w->set[0]<0)return w->is_day;return m>=w->rise[0]&&m<w->set[0];}

// rolling text: split into lines that fit a width (Tiny5)
#define WRAP_MAX 48
static void wrap_into(const char *s,int width,char (*wl)[40],int *np){int wn=0;char cur[40]="";int cl=0;
    while(*s&&wn<WRAP_MAX){while(*s==' ')s++;if(!*s)break;const char *e=s;while(*e&&*e!=' ')e++;int L=e-s;if(L>38)L=38;
        char t[80];if(cl){snprintf(t,sizeof t,"%s %.*s",cur,L,s);}else snprintf(t,sizeof t,"%.*s",L,s);
        if(Sw(t)<=width&&strlen(t)<39){strcpy(cur,t);cl=strlen(cur);s=e;}
        else if(!cl){snprintf(cur,sizeof cur,"%.*s",L,s);strcpy(wl[wn++],fit(cur,width,false));cur[0]=0;cl=0;s=e;}
        else{strcpy(wl[wn++],cur);cur[0]=0;cl=0;}}
    if(cl&&wn<WRAP_MAX)strcpy(wl[wn++],cur);*np=wn;}

// ---------------------------------------------------------------- lists
static int list_n,list_right;static const char *list_items[40],*list_vals[40];   // list_right: where names must stop (0: the usual)
static void list(int y0,int n,bool vals){
    int len=list_n,o=sel-(n>>1);if(o>len-n)o=len-n;if(o<0)o=0;
    for(int i=0;i<n&&o+i<len;i++){int y=y0+i*14;bool on=o+i==sel;if(on)sel1(3,y-1,len>n?117:122,14);
        int right=list_right?list_right:len>n?116:120,vw=0;const char *v=vals&&list_vals[o+i]&&*list_vals[o+i]?list_vals[o+i]:NULL;
        if(v){int nw=Jw(list_items[o+i],1);int room=right-(7+nw+6);if(room<44)room=44;   // the value keeps at least 44 pixels; the name is cut instead
            v=fit(v,room,false);vw=Sw(v);Sr(v,right,y+3,on?0:1);}
        J(fit(list_items[o+i],right-7-(v?vw+6:0),true),7,y,on?0:1,1);}
    list_right=0;
    if(len>n){int h=n*14-2,t=(int)lround((double)h*n/len);if(t<4)t=4;box(123,y0+(int)lround((double)(h-t)*o/(len-n)),1,t,1);}
}

// ---------------------------------------------------------------- Wi-Fi
static char wifi[33],pw[65];static ap_t nets[16];static int nnets;static int join_fail;
static void scan(void){p_scan();go(S_SCAN,0);}
static void join(const char *ssid,const char *pass){if(ssid!=wifi){char t[33];snprintf(t,sizeof t,"%s",ssid);memcpy(wifi,t,33);}p_join(wifi,pass);go(S_JOIN,0);}

// ---------------------------------------------------------------- keyboard (Wi-Fi password and town names)
enum{KB_PW,KB_TOWN};
static struct{int k,i;uint32_t bad;const char *msg;}kb;static int caps;
static char town[32];
// town names while you type: a quiet search a moment after each letter, best guesses first
static place_t sug[6];static int nsug;static char sug_q[32];static uint32_t sug_due;static bool sug_done;static int sug_col,sug_i;static int town_letters(void){int n=0;for(int i=0;town[i];i++)if(isalpha((unsigned char)town[i]))n++;return n;}
static void town_changed(void){if(town_letters()>=3){sug_due=now+450;sug_done=false;
        // keep the ideas that still fit while the new search runs
        int k=0,l=strlen(town);for(int i=0;i<nsug;i++)if(!strncasecmp(sug[i].name,town,l))sug[k++]=sug[i];nsug=k;sug_i=0;}else{sug_due=0;nsug=0;sug_q[0]=0;sug_done=false;}}
static const char LOW[]="abcdefghijklmnopqrstuvwxyz0123456789-_.@!#$%&*+=?";
static const char SYM[]=" ,;:'\"/\\|()[]{}<>^~`0123456789-_.@!#$%&*+=?";
static const char TOWN[]="abcdefghijklmnopqrstuvwxyz -'.\b\n";
static char kset[64];
static const char *kchars(int *cols,int *ch){
    if(kb.k==KB_PW){int n=0;for(const char*p=caps==2?SYM:LOW;*p;p++)kset[n++]=caps==1&&*p>='a'&&*p<='z'?*p-32:*p;kset[n++]=1;kset[n++]='\b';kset[n++]='\n';kset[n]=0;*cols=13;*ch=9;return kset;}   // 9 rows a key: a letter's tail stays clear of the highlight under it
    *cols=11;*ch=10;return TOWN;
}
static void keys(int k){kb.k=k;kb.i=0;kb.bad=0;caps=0;if(k==KB_TOWN&&!town[0]){nsug=0;sug_due=0;sug_q[0]=0;sug_done=false;}go(S_KEYS,0);}
static void key_draw_(char q,int x,int y,int w,int h,bool on);
static void key_draw(char q,int x,int y,int w,int h,bool on){GRP_BEGIN("key");key_draw_(q,x,y,w,h,on);GRP_END;}
static void key_draw_(char q,int x,int y,int w,int h,bool on){int c=on?0:1;if(on)sel1(x,y,w,h);int cx=x+(w>>1),cy=y+(h>>1);
    if(q=='\n'){line(cx-3,cy,cx-1,cy+2,c);line(cx-1,cy+2,cx+3,cy-2,c);}
    else if(q=='\b'){line(cx-3,cy,cx+3,cy,c);line(cx-3,cy,cx-1,cy-2,c);line(cx-3,cy,cx-1,cy+2,c);}
    else if(q==1){if(caps==2)S("ab",cx-3,cy-2,c);else{line(cx,cy-3,cx-3,cy,c);line(cx,cy-3,cx+3,cy,c);box(cx-1,cy,3,3,c);if(caps==1)box(cx-2,cy-1,5,1,c);}}
    else if(q==' '){box(cx-3,cy+1,7,1,c);box(cx-3,cy,1,1,c);box(cx+3,cy,1,1,c);}
    else if(q=='`'){S("'",cx-1,cy-2,c);}
    else{char s[2]={q,0};S(s,cx-(Sw(s)>>1),cy-2,c);}}

// ---------------------------------------------------------------- places and fetching
enum{J_NONE,J_WX,J_FIND,J_AUTO,J_SUGGEST,J_AIR,J_ALERT};static int job,job_place,auto_try;
static place_t found[6];static int nfound;static place_t autop;static int grp;
// towns in the country you're already using come first: your places, or where Find me guessed
static void bias(place_t *p,int n){const char *cc=SV.np?SV.pl[SV.cur].cc:autop.cc;if(!cc[0])return;
    place_t t[6];int k=0;for(int i=0;i<n;i++)if(!strcmp(p[i].cc,cc))t[k++]=p[i];for(int i=0;i<n;i++)if(strcmp(p[i].cc,cc))t[k++]=p[i];memcpy(p,t,n*sizeof *p);}
static void fetch(int i){if(job!=J_NONE||p_net()!=NET_UP)return;char u[WX_URL_MAX];wx_url_forecast(u,&SV.pl[i]);p_get(u);job=J_WX;job_place=i;W_try[i]=now;}
static void fetch_air(int i){char u[WX_URL_MAX];wx_url_air(u,&SV.pl[i]);p_get(u);job=J_AIR;job_place=i;A_try[i]=now;}
static void fetch_alerts(int i){char u[WX_URL_MAX];wx_url_alerts(u,&SV.pl[i]);p_get(u);job=J_ALERT;job_place=i;AL_try[i]=now;}
static void find_town(void){char u[WX_URL_MAX];wx_url_search(u,town);p_get(u);job=J_FIND;go(S_FIND,0);}
static void find_me(void){auto_try=0;p_get(WX_AUTO_URL[0]);job=J_AUTO;go(S_AUTO,0);}
static void add_place(const place_t *p){
    for(int i=0;i<SV.np;i++)if(!strcmp(SV.pl[i].name,p->name)&&fabsf(SV.pl[i].lat-p->lat)<0.05f&&fabsf(SV.pl[i].lon-p->lon)<0.05f){SV.cur=i;goto done;}   // already there
    if(SV.np>=MAXP){go(S_FULL,0);return;}
    SV.pl[SV.np]=*p;SV.cur=SV.np++;W_have[SV.cur]=false;W_old[SV.cur]=false;W_fails[SV.cur]=0;extras_reset(SV.cur);
    if(!SV.units_set&&p->cc[0]){SV.f=wx_fahrenheit_country(p->cc);SV.units_set=1;}   // the first place picks °C or °F; Settings can change it
done:
    save();from_menu=false;page=P_NOW;go(S_WX,0);fetch(SV.cur);
}
static void remove_place(int i){if(i<0||i>=SV.np)return;for(int k=i;k<SV.np-1;k++){SV.pl[k]=SV.pl[k+1];W[k]=W[k+1];W_at[k]=W_at[k+1];W_have[k]=W_have[k+1];W_old[k]=W_old[k+1];W_try[k]=W_try[k+1];W_fails[k]=W_fails[k+1];
        A[k]=A[k+1];A_at[k]=A_at[k+1];A_try[k]=A_try[k+1];AL[k]=AL[k+1];AL_at[k]=AL_at[k+1];AL_try[k]=AL_try[k+1];AL_heard[k]=AL_heard[k+1];}
    SV.np--;if(SV.cur>=SV.np)SV.cur=SV.np?SV.np-1:0;save();}
static void job_poll(void){
    if(job==J_NONE)return;const char *b;int code;int st=p_got(&b,&code);if(st==WEB_BUSY||st==WEB_IDLE)return;
    int j=job;job=J_NONE;bool ok=st==WEB_OK&&code==200;
    if(j==J_WX){int i=job_place;if(i>=SV.np)return;wx_t t;
        if(ok&&wx_parse_forecast(b,&t)){W[i]=t;W_at[i]=now;bool first=!W_have[i]||W_old[i];W_have[i]=true;W_old[i]=false;W_fails[i]=0;if(i==SV.cur){keep_last();if(first&&scr==S_WX&&page==P_NOW)s_ready();}}
        else W_fails[i]++;}
    else if(j==J_AIR){int i=job_place;if(i>=SV.np)return;aq_t a;if(ok&&wx_parse_air(b,&a)){A[i]=a;A_at[i]=now;}}
    else if(j==J_ALERT){int i=job_place;if(i>=SV.np||!W_have[i])return;alerts_t t;
        if(ok&&wx_parse_alerts(b,SV.pl[i].cc,utc_min_now(i),&t)){
            bool fresh=false;for(int x=0;x<t.n;x++){bool was=false;for(int y=0;y<AL[i].n&&AL[i].ok;y++)if(!strcmp(AL[i].a[y].name,t.a[x].name))was=true;if(!was)fresh=true;}
            AL[i]=t;AL_at[i]=now;
            if(fresh&&i==SV.cur&&scr==S_WX){s_warn();say(t.n>1?"WEATHER WARNINGS":"WEATHER WARNING");}   // a warning you haven't been told about yet
            AL_heard[i]=t.n;}}
    else if(j==J_FIND){if(scr!=S_FIND)return;int n=ok?wx_parse_search(b,found,6):-1;
        if(n>0){bias(found,n);nfound=n;go(S_RESULTS,0);}else{kb.msg=n==0?"NO TOWN BY THAT NAME":"COULDN'T SEARCH. TRY AGAIN";go(S_NOFIND,n==0?0:1);s_oops();}}
    else if(j==J_SUGGEST){if(scr!=S_KEYS||kb.k!=KB_TOWN||strcmp(sug_q,town))return;   // an old search: a newer one is on its way
        place_t t[6];int n=ok?wx_parse_search(b,t,6):-1;if(n<0){sug_due=now+3000;return;}
        bias(t,n);memcpy(sug,t,sizeof t);nsug=n;sug_i=0;sug_done=true;}
    else if(j==J_AUTO){if(scr!=S_AUTO)return;
        if(ok&&wx_parse_auto(auto_try,b,&autop)){go(S_AUTOOK,0);s_pick();}
        else if(++auto_try<3){p_get(WX_AUTO_URL[auto_try]);job=J_AUTO;}
        else{go(S_NOFIND,2);s_oops();}}
}
static void keep_fresh(void){   // the shown place every 15 minutes; after a miss, again in 1 minute, slowing to 10
    if(job!=J_NONE||p_net()!=NET_UP||!SV.np||(scr==S_KEYS&&kb.k==KB_TOWN))return;int i=SV.cur;
    uint32_t wait=W_fails[i]?(uint32_t)(60000<<(W_fails[i]>4?4:W_fails[i]-1)):REFRESH_MS;if(wait>600000&&W_fails[i])wait=600000;
    uint32_t last=W_fails[i]?W_try[i]:W_at[i];
    if(!W_have[i]||W_old[i]){if(!W_try[i]||now-W_try[i]>(W_fails[i]?wait:0))fetch(i);}
    else if(now-last>=wait)fetch(i);
    if(job!=J_NONE)return;
    // the shown place is fresh: its air quality every hour and its warnings every 10 minutes (after a miss, again in 5 and 3 minutes)
    if(W_have[i]&&!W_old[i]){
        if((!A_at[i]||now-A_at[i]>=AIR_MS)&&(!A_try[i]||now-A_try[i]>=(A_at[i]&&A_try[i]<=A_at[i]?0u:300000u))){fetch_air(i);return;}
        if(alerts_on(i)&&(!AL_at[i]||now-AL_at[i]>=ALERT_MS)&&(!AL_try[i]||now-AL_try[i]>=(AL_at[i]&&AL_try[i]<=AL_at[i]?0u:180000u))){fetch_alerts(i);return;}}
    // then get the others ready too, one at a time, so switching places is instant
    for(int j=0;j<SV.np;j++){if(j==i)continue;
        uint32_t wj=W_fails[j]?(uint32_t)(60000<<(W_fails[j]>4?4:W_fails[j]-1)):REFRESH_MS;if(wj>600000&&W_fails[j])wj=600000;
        bool due=!W_have[j]||W_old[j]?(!W_try[j]||now-W_try[j]>(W_fails[j]?wj:30000)):(now-(W_fails[j]?W_try[j]:W_at[j])>=wj);
        if(due){fetch(j);return;}}
}
// Wi-Fi that drops while you're watching the weather comes back by itself
static uint32_t rejoin_at;
static void keep_wifi(void){if(scr<S_WX||p_net()==NET_UP||p_net()==NET_JOINING)return;if(now<rejoin_at)return;rejoin_at=now+20000;char s[33],p[65];if(p_shared_wifi(s,p))p_join(s,p);}

// ---------------------------------------------------------------- the light show: every kind of sky, on the screen and in the lights
typedef struct{int kind;bool day;float temp,wind;const char *name;}fx_t;
static const fx_t FX[]={{K_CLEAR,true,22,4,"Blue sky"},{K_PARTLY,true,17,10,"Sun and cloud"},{K_CLEAR,false,6,2,"Starry night"},{K_CLOUDY,true,9,14,"Cloudy"},
    {K_FOG,true,4,3,"Fog"},{K_RAIN,true,12,12,"Rain"},{K_HEAVYRAIN,true,15,25,"Downpour"},{K_THUNDER,false,24,30,"Lightning"},{K_SNOW,true,-6,8,"Snow"},{K_FZRAIN,true,-2,10,"Freezing rain"}};
#define NFX ((int)(sizeof FX/sizeof FX[0]))
static int fx_i;static uint32_t fx_at;
// ---------------------------------------------------------------- lightning (the screen, the lights and the thunder all follow it)
static uint32_t next_strike,strike_at;static int strike_bolt,strike_str,thunder_in;static bool thunder_due;
static int flash_level(void){if(!strike_at)return 0;uint32_t d=now-strike_at;if(d<70)return 3;if(d<120)return 1;if(d<190)return 3;if(d<300)return 2;if(d<420)return 1;return 0;}
static int lightning_kind(void){if(scr==S_SHOW)return FX[fx_i].kind;const wx_t *w=cw();if(!w)return -1;return wx_kind(w->code);}
static void storm_tick(void){
    int k=lightning_kind();bool show=(scr==S_WX&&page==P_NOW)||scr==S_SHOW;
    if((k!=K_THUNDER&&k!=K_HAIL)||!show){next_strike=0;return;}
    if(!next_strike)next_strike=now+(scr==S_SHOW?300:500)+p_rand()%(scr==S_SHOW?600:1500);
    if(now>=next_strike){strike_at=now;strike_bolt=p_rand()%1000;strike_str=1+p_rand()%3;next_strike=scr==S_SHOW?now+1100+p_rand()%2000:now+(k==K_HAIL?1800:1500)+p_rand()%4500;thunder_in=150+p_rand()%1400;thunder_due=true;}
    if(thunder_due&&now-strike_at>=(uint32_t)thunder_in){thunder_due=false;s_thunder(strike_str);}
    if(strike_at&&now-strike_at>600)strike_at=0;
}
// little sounds of the weather on the main page (only with sound on)
static uint32_t amb_at;
static void ambience(void){
    if(scr==S_SHOW){if(!SV.snd||qn)return;if(!amb_at){amb_at=now+800;return;}if(now<amb_at)return;int k=FX[fx_i].kind;   // the show has its sounds too
        if(k==K_RAIN||k==K_HEAVYRAIN){s_drop();amb_at=now+(k==K_HEAVYRAIN?500:1100)+p_rand()%900;}else if(k==K_CLEAR&&FX[fx_i].day){s_chirp();amb_at=now+3500+p_rand()%2000;}else amb_at=now+1500;return;}
    const wx_t *w=cw();if(!w||!SV.snd||scr!=S_WX||page!=P_NOW||qn)return;
    if(!amb_at){amb_at=now+3000;return;}if(now<amb_at)return;
    int k=wx_kind(w->code);bool day=day_now(w,SV.cur);int lm=local_min(w,SV.cur);
    if(k==K_RAIN||k==K_HEAVYRAIN||k==K_DRIZZLE){s_drop();amb_at=now+(k==K_HEAVYRAIN?900:k==K_DRIZZLE?5000:2200)+p_rand()%2500;return;}
    if(w->gust>=45||w->wind>=30){s_whistle();amb_at=now+14000+p_rand()%14000;return;}
    if(day&&k<=K_PARTLY&&w->temp>2&&lm<12*60){s_chirp();amb_at=now+18000+p_rand()%20000;return;}
    amb_at=now+5000;   // snow, fog and grey skies are quiet
}

// ---------------------------------------------------------------- lights
static uint8_t LED[9][3];
static int al_i;   // which warning the warnings page is showing
static void rgb(int i,float r,float g,float b){LED[i][0]=r<0?0:r>255?255:(int)r;LED[i][1]=g<0?0:g>255?255:(int)g;LED[i][2]=b<0?0:b>255?255:(int)b;}
static void mix(int i,float r,float g,float b,float a){if(a<=0)return;if(a>1)a=1;rgb(i,LED[i][0]*(1-a)+r*a,LED[i][1]*(1-a)+g*a,LED[i][2]*(1-a)+b*a);}
// the 6 under the arrows: 0 at the top, 1 and 2 under it, 3, 4 and 5 along the bottom
static const int ROW[6]={0,1,1,2,2,2};static const float LX[6]={.2f,0,.75f,0,.7f,1.4f};   // across, left to right
static const int COLS[3][3]={{0,-1,-1},{1,2,-1},{3,4,5}};
static void temp_colour(float c,float *o){   // cold violet, blue, ice, green, yellow, orange, hot red
    static const float T[8]={-30,-15,0,10,18,25,32,40};static const float C[8][3]={{120,40,255},{20,70,255},{140,220,255},{40,230,90},{230,230,30},{255,140,10},{255,40,10},{255,0,40}};
    if(c<=T[0]){memcpy(o,C[0],12);return;}if(c>=T[7]){memcpy(o,C[7],12);return;}
    for(int i=0;i<7;i++)if(c<T[i+1]){float a=(c-T[i])/(T[i+1]-T[i]);for(int k=0;k<3;k++)o[k]=C[i][k]+(C[i+1][k]-C[i][k])*a;return;}}
static uint32_t drop_t[6];   // falling drops and flakes: when each column's drop started
static float ft(float x){return x-floorf(x);}
static void sky_lights(int k,bool day,float wind,float t){
    switch(k){
    case K_CLEAR: case K_MOSTLY: case K_PARTLY:
        for(int i=0;i<6;i++){if(day){float sh=.85f+.15f*sinf(t*1.3f+i*1.7f);rgb(i,12*sh,80*sh,255*sh);}else{rgb(i,3,6,40);}}
        if(day){float p=.8f+.2f*sinf(t*2.1f);rgb(0,255*p,165*p,25*p);}else{rgb(0,70,80,120);for(int i=1;i<6;i++){float tw=sinf(t*(2.3f+i*.7f)+i*5);if(tw>.93f)mix(i,200,210,255,(tw-.93f)*14);}}
        if(k!=K_CLEAR){int n=k==K_MOSTLY?1:2;float sp=.05f+wind*.004f;for(int c=0;c<n;c++){float cx=ft(t*sp+c*.5f)*2.6f-.6f;
            for(int i=0;i<6;i++){float d=fabsf(LX[i]-cx);float a=1-d/.55f;if(a>0)mix(i,day?190:40,day?195:42,day?205:55,a*.9f);}}}
        break;
    case K_CLOUDY:{float b=.75f+.25f*sinf(t*.7f);for(int i=0;i<6;i++){float w=.85f+.15f*sinf(t*.9f+LX[i]*2);float v=(day?85:22)*b*w;rgb(i,v,v*1.04f,v*1.15f);}break;}
    case K_FOG:{for(int i=0;i<6;i++){float w=.5f+.5f*sinf(t*.5f+LX[i]*1.5f+ROW[i]);float v=(day?60:16)*(.55f+.45f*w);rgb(i,v,v,v*1.05f);}break;}
    default:{   // rain, drizzle, snow, ice, storms
        bool snow=k==K_SNOW||k==K_HEAVYSNOW,ice=k==K_FZRAIN||k==K_FZDRIZZLE,storm=k==K_THUNDER||k==K_HAIL,dz=k==K_DRIZZLE||k==K_FZDRIZZLE;
        float base[3]={snow?10:ice?10:storm?14:5,snow?12:ice?24:storm?2:14,snow?28:ice?40:storm?34:48};if(day&&!storm)for(int c=0;c<3;c++)base[c]*=1.6f;
        for(int i=0;i<6;i++)rgb(i,base[0],base[1],base[2]);
        float drop[3]={snow?235:ice?150:60,snow?240:ice?240:140,snow?255:255};
        int every=snow?(k==K_HEAVYSNOW?260:520):dz?900:k==K_HEAVYRAIN?140:storm?260:320;int rowms=snow?380:dz?240:110;
        // a new drop starts at the top of a column now and then, then falls down through the rows
        uint32_t ms=(uint32_t)(t*1000);
        for(int c=0;c<3;c++){if(ms-drop_t[c]>(uint32_t)(rowms*3+every+(int)(p_rand()%(every+1)))&&p_rand()%4==0)drop_t[c]=ms;}
        for(int c=0;c<3;c++){uint32_t d=ms-drop_t[c];int r=d/rowms;float f=1-(float)(d%rowms)/rowms;if(r>2)continue;
            // column c: in row r, the light under that column
            int i=r==0?0:r==1?(c==0?1:2):(c==0?3:c==1?4:5);if(r==0&&c!=1&&!snow)continue;mix(i,drop[0],drop[1],drop[2],(.55f+.45f*f)*(snow?.8f:1));}
        if(ice){for(int i=0;i<6;i++){float g=sinf(t*7.1f+i*13);if(g>.97f)mix(i,255,255,255,(g-.97f)*30);}}
        if(k==K_HAIL){for(int i=0;i<6;i++){float g=sinf(t*11.3f+i*7);if(g>.95f)mix(i,255,255,255,(g-.95f)*20);}}
        break;}
    }
    (void)COLS;
}
static void lights(void){
    float t=now*.001f;memset(LED,0,sizeof LED);
    if(SV.lights==1&&scr!=S_SHOW){p_leds(LED);return;}   // the light show plays even with the lights off: you asked for it
    if(scr==S_SHOW){const fx_t *f=&FX[fx_i];sky_lights(f->kind,f->day,f->wind,t);float c[3];temp_colour(f->temp,c);
        for(int i=0;i<3;i++){float b=(i==1?1.f:.6f)*(.8f+.2f*sinf(t*1.6f+i));rgb(6+i,c[0]*b,c[1]*b,c[2]*b);}
        int fl=flash_level();if(fl){float a=fl/3.f;for(int i=0;i<9;i++)mix(i,255,250,235,a);}
    }else{
    const wx_t *w=cw();
    if(w&&scr>=S_WX){
        int k=wx_kind(w->code);bool day=day_now(w,SV.cur);
        if(page==P_3DAY||page==P_5DAY||page==P_HOURS){   // forecast pages: the lights show tomorrow's sky, softly
            int kk=w->nd>1?wx_kind(w->dcode[1]):k;sky_lights(kk,true,w->dwind[1],t);for(int i=0;i<6;i++)rgb(i,LED[i][0]*.7f,LED[i][1]*.7f,LED[i][2]*.7f);}
        else sky_lights(k,day,w->wind,t);
        float c[3];temp_colour(w->temp,c);float br[3]={.55f,1.f,.75f};
        for(int i=0;i<3;i++){float b=br[i]*(.8f+.2f*sinf(t*1.6f+i));rgb(6+i,c[0]*b,c[1]*b,c[2]*b);}
        const alerts_t *al=cal();
        if(al&&(page==P_NOW||page==P_ALERT)){   // a weather warning: the 3 by the buttons breathe its colour, slowly
            const alert_t *a=&al->a[page==P_ALERT&&al_i<al->n?al_i:0];
            float wc[3]={150,150,170};if(a->colour=='r'){wc[0]=255;wc[1]=18;wc[2]=8;}else if(a->colour=='o'){wc[0]=255;wc[1]=105;wc[2]=0;}else if(a->colour=='y'){wc[0]=255;wc[1]=200;wc[2]=0;}
            float b=.3f+.7f*(.5f+.5f*sinf(t*2.0f));for(int i=0;i<3;i++){float bb=b*(i==1?1.f:.75f);rgb(6+i,wc[0]*bb,wc[1]*bb,wc[2]*bb);}}
        int fl=flash_level();if(fl){float a=fl/3.f;for(int i=0;i<9;i++)mix(i,255,250,235,a);}
    }else{   // setting up: a calm blue breath, brighter while waiting on the network
        bool busy=scr==S_JOIN||scr==S_SCAN||scr==S_FIND||scr==S_AUTO;
        for(int i=0;i<6;i++){float b=.25f+.2f*sinf(t*(busy?4:1.5f)-LX[i]*2-ROW[i]);rgb(i,20*b*2,90*b*2,200*b*2);}
        for(int i=6;i<9;i++){float b=.3f+.15f*sinf(t*1.5f+i);rgb(i,30*b,120*b,255*b);}
        if(scr==S_NOWIFI||scr==S_NOFIND){for(int i=0;i<9;i++)rgb(i,90+60*sinf(t*3),25,5);}
    }}
    static const float BR[3]={.35f,.65f,1.f};float b=BR[SV.bright<3?SV.bright:1];
    for(int i=0;i<9;i++)for(int c=0;c<3;c++)LED[i][c]=(uint8_t)(LED[i][c]*b);
    p_leds(LED);
}

// ---------------------------------------------------------------- the weather pages
static void badge(const char *s,int x,int y){int w=Sw(s);box(x-1,y-1,w+3,7,0);S(s,x,y,1);}
static void no_data(const char *what){
    // the same heading as the weather, then a calm note in the middle while the weather is on its way
    char pl[40];snprintf(pl,sizeof pl,"%s",SV.pl[SV.cur].name);upper(pl);S(fit(pl,120,false),4,3,1);hline(3,124,10,1);
    bool fail=W_fails[SV.cur]&&p_net()==NET_UP;
    const char *l1=p_net()!=NET_UP?"Waiting for Wi-Fi":fail?"No answer yet":"Getting weather";
    Jm(l1,22,1,1);if(fail)Sm("TRYING AGAIN SOON",37,1);
    else for(int d=0;d<3;d++)if(((now/300)%4)>(uint32_t)d)box(58+d*5,40,2,2,1);
    (void)what;
}

// little pictures drawn from rows of text: # is a lit pixel
static void glyph(const char *const *rows,int n,int x,int y,const char *what){GRP_BEGIN(what);for(int r=0;r<n;r++)for(int c=0;rows[r][c];c++)if(rows[r][c]=='#')dot(x+c,y+r,1);GRP_END;}
static const char *G_THERMO[7]={".#.","#.#","#.#","#.#","###","###",".#."};
static const char *G_WIND[7]={"....##.","#####.#","......#","###....",".......","######.",".....#."};
static const char *G_DROP[7]={"..#..","..#..",".###.",".###.","#####","#####",".###."};
static const char *G_FLAKE[7]={"#..#..#",".#.#.#.","..###..","#######","..###..",".#.#.#.","#..#..#"};
static const char *G_DROP5[5]={"..#..",".###.","#####","#####",".###."};
static const char *G_FLAKE5[5]={"#.#.#",".###.","#####",".###.","#.#.#"};
static const char *G_UP[3]={"..#..",".###.","#####"};
static const char *G_WARN[8]={"....#....","...#.#...","..#.#.#..","..#.#.#..",".#..#..#.",".#.....#.","#...#...#","#########"};
static const char *G_DOWN[3]={"#####",".###.","..#.."};
// a reading with its picture in front, centred on cx
static void stat(const char *const *g,int gw,const char *v,int cx,int y){int w=gw+3+Sw(v);int x=cx-w/2;glyph(g,7,x,y,"stat icon");S(v,x+gw+3,y+1,1);}
// the main page. Rows: the place and the time 3-7, a line at 10, the sky and the temperature 12-37, what it's doing 39-50,
// a line at 52, and feels like, wind and the chance of rain or snow 54-60
static void page_now(void){
    const wx_t *w=cw();if(!w){no_data("now");return;}
    int k=wx_kind(w->code);bool day=day_now(w,SV.cur);int fl=flash_level();
    const char *note=p_net()!=NET_UP?"NO WI-FI":(job==J_WX&&job_place==SV.cur&&W_old[SV.cur])?"UPDATING":(W_old[SV.cur]||now-W_at[SV.cur]>45*60000)?"OLD":NULL;
    char rt[16];if(note)snprintf(rt,sizeof rt,"%s",note);else clock_str(rt,local_min(w,SV.cur));
    int rw=Sw(rt);if(note)badge(rt,124-rw,3);else Sr(rt,124,3,1);
    char pl[40];snprintf(pl,sizeof pl,"%s",SV.pl[SV.cur].name);upper(pl);S(fit(pl,124-rw-10,false),4,3,1);
    hline(3,124,10,1);
    art_icon(k,day,19,26,1,now);
    char t[16];tstr(t,w->temp);int tw=Jw(t,2);J(t,39,13,1,2);
    // today's high and low, each with a little arrow
    char a[12],b[12];tstr(a,wx_today_high(w));tstr(b,wx_tonight_low(w));
    int hw=Jw(a,1)>Jw(b,1)?Jw(a,1):Jw(b,1);
    if(39+tw+6<=124-hw-8){Jr(a,124,13,1,1);Jr(b,124,26,1,1);glyph(G_UP,3,124-Jw(a,1)-8,16,"up");glyph(G_DOWN,3,124-Jw(b,1)-8,29,"down");}
    else{Sr(a,124,16,1);Sr(b,124,28,1);glyph(G_UP,3,124-Sw(a)-8,17,"up");glyph(G_DOWN,3,124-Sw(b)-8,29,"down");}   // a long temperature: the high and low go small
    // what it's doing, in words: "Light snow"
    char wd[40];snprintf(wd,sizeof wd,"%s",wx_word(w->code,day));for(int i=1;wd[i];i++)wd[i]=tolower((unsigned char)wd[i]);
    // it takes turns with rain or snow in the next hour, and any weather warning, about 3 seconds each
    char soon[32];const char *sl=wx_soon(w,local_min(w,SV.cur),soon);const alerts_t *al=cal();
    int nt=1+(sl?1:0)+(al?al->n:0),turn=nt>1?(int)((now/3200)%nt):0;
    if(turn==0)J(fit(wd,120,true),4,39,1,1);
    else if(sl&&turn==1){if(!strncmp(sl,"Dry",3))J(sl,4,39,1,1);else{bool fl2=!strncmp(sl,"Snow",4);glyph(fl2?G_FLAKE:G_DROP,7,4,41,"soon icon");J(fit(sl,120-(fl2?7:5)-5,true),4+(fl2?7:5)+5,39,1,1);}}
    else{const alert_t *a=&al->a[turn-1-(sl?1:0)];glyph(G_WARN,8,4,40,"warn icon");
        int nw=Jw(a->name,1);if(nw<=110)J(a->name,15,39,1,1);
        else{int over=nw-110,ph=(int)(now%3200),off=ph<500?0:(ph-500)*over/2200;if(off>over)off=over;   // a long name rolls along so all of it shows in its turn
            clip_on(15,38,110,13);J(a->name,15-off,39,1,1);clip_off();}}
    hline(3,124,52,1);
    char v[24];
    tstr(a,w->feels);stat(G_THERMO,3,a,22,54);
    int wk=wx_round(wx_w_show(w->wind,SV.f));snprintf(v,sizeof v,"%d %s",wk,SV.f?"MPH":"KM/H");stat(G_WIND,7,v,64,54);
    int kd=wx_kind(w->dcode[0]);bool sn=wx_cold_kind(kd)||w->dmax[0]<0;snprintf(v,sizeof v,"%d%%",w->dpop[0]<0?0:w->dpop[0]);stat(sn?G_FLAKE:G_DROP,sn?7:5,v,106,54);
    if(fl>=3)xbox(2,2,124,60);   // lightning lights up the whole screen
}
// a tile on the Today page: a small label, then a big reading with an optional small word after it
static void tile(int cx,int y,const char *lab,const char *big,const char *small){
    S(lab,cx-Sw(lab)/2,y,1);
    int bw=Jw(big,1),sw=small&&*small?Sw(small)+3:0;
    if(bw+sw<=38){int x=cx-(bw+sw)/2;J(big,x,y+7,1,1);if(sw)S(small,x+bw+3,y+12,1);}
    else{char t[32];snprintf(t,sizeof t,"%s%s%s",big,sw?" ":"",sw?small:"");S(fit(t,38,false),cx-Sw(fit(t,38,false))/2,y+10,1);}}
// Today: six tiles in two rows, then the daylight with the sun on its way across
static void page_today(void){
    const wx_t *w=cw();if(!w){no_data("today");return;}
    char t[40],v[40],a[12],b[12];int lm=local_min(w,SV.cur);clock_str(a,lm);snprintf(t,sizeof t,"%s %s",WX_DAY3[local_dow(w,lm)],a);
    title("Today",t);
    tstr(a,w->feels);tile(23,13,"FEELS",a,NULL);
    int wk=wx_round(wx_w_show(w->wind,SV.f)),gk=wx_round(wx_w_show(w->gust,SV.f));
    char gl[20];bool gusty=gk>=wk+10;snprintf(gl,sizeof gl,"GUSTS %d",gk);   // a gusty day: the label takes turns with the gusts
    snprintf(v,sizeof v,"%d",wk);tile(64,13,gusty&&(now/2600)%2?gl:SV.f?"WIND MPH":"WIND KM/H",v,wk?wx_compass(w->wdir):"");
    {const char *aw;int q=wx_air_level(&A[SV.cur],SV.pl[SV.cur].cc,&aw);if(q>=0){if(!strcmp(SV.pl[SV.cur].cc,"CA")&&q>10)strcpy(v,"10+");else snprintf(v,sizeof v,"%d",q);tile(105,13,"AIR",v,aw);}else tile(105,13,"AIR","-",NULL);}
    int k=wx_kind(w->dcode[0]);snprintf(v,sizeof v,"%d%%",w->dpop[0]<0?0:w->dpop[0]);tile(23,33,wx_cold_kind(k)||w->dmax[0]<0?"SNOW":"RAIN",v,NULL);
    if(w->hum>=0)snprintf(v,sizeof v,"%d%%",w->hum);else strcpy(v,"-");tile(64,33,"HUMIDITY",v,NULL);
    if(w->uv[0]>=0){int u=wx_round(w->uv[0]);snprintf(v,sizeof v,"%d",u);tile(105,33,"UV",v,u<3?"LOW":u<6?"MOD":u<8?"HIGH":u<11?"V.HIGH":"EXTREME");}else tile(105,33,"UV","-",NULL);
    // the daylight: sunrise on the left, sunset on the right, the sun between them where it is now
    if(w->rise[0]>=0&&w->set[0]>=0){clock_str(a,w->rise[0]);clock_str(b,w->set[0]);S(a,4,55,1);Sr(b,124,55,1);
        int t0=4+Sw(a)+6,t1=124-Sw(b)-6;float f=(float)(lm-w->rise[0])/(float)(w->set[0]-w->rise[0]);bool up=f>=0&&f<=1;if(f<0)f=0;if(f>1)f=1;
        int sx=t0+3+(int)lroundf(f*(t1-t0-6));
        GRP_BEGIN("daylight");for(int x=t0;x<=t1;x+=2)if(abs(x-sx)>4)dot(x,57,1);GRP_END;
        if(up)disc(sx,57,2,1);else circ(sx,57,2,1);}   // a full sun by day, an empty ring at night
    else Sm(w->is_day?"SUN UP ALL DAY":"SUN DOWN ALL DAY",55,1);
}
static void page_hours(void){
    const wx_t *w=cw();if(!w||w->nh<2){no_data("hours");return;}
    title("Next 12 hours",NULL);
    int n=w->nh<13?w->nh:13;float lo=1e9,hi=-1e9;for(int i=0;i<n;i++){float v=wx_t_show(w->htemp[i],SV.f);if(v<lo)lo=v;if(v>hi)hi=v;}
    if(hi-lo<4){float m=(hi+lo)/2;hi=m+2;lo=m-2;}
    int x0=10,x1=118,y0=22,y1=39;
    int px_[13],py_[13];for(int i=0;i<n;i++){px_[i]=x0+(x1-x0)*i/(n-1);float v=wx_t_show(w->htemp[i],SV.f);py_[i]=y1-(int)lroundf((v-lo)/(hi-lo)*(y1-y0));}
    // the temperature as a smooth thick line, with the chance of rain or snow as bars standing on the base line under it
    GRP_BEGIN("chart");
    for(int i=0;i<n;i++){int p=w->hpop[i];if(p<=0)continue;int h=(p*7+50)/100;if(h<1)h=1;box(px_[i]-1,50-h,3,h,1);}
    hline(x0-2,x1+2,50,1);
    for(int i=0;i+1<n;i++){line(px_[i],py_[i],px_[i+1],py_[i+1],1);line(px_[i],py_[i]+1,px_[i+1],py_[i+1]+1,1);}
    for(int i=0;i<n;i+=3){disc(px_[i],py_[i],2,1);}
    GRP_END;
    for(int i=0;i<n;i+=3){char t[12];snprintf(t,sizeof t,"%d`",wx_round(wx_t_show(w->htemp[i],SV.f)));int tw=Sw(t);int x=px_[i]-tw/2;if(x<3)x=3;if(x+tw>124)x=124-tw;int y=py_[i]-9;if(y<13)y=py_[i]+5;box(x-1,y-1,tw+2,7,0);S(t,x,y,1);
        char h[8];hour_str(h,w->h0+i);if(i==0)strcpy(h,"NOW");int hw=Sw(h);x=px_[i]-hw/2;if(x<3)x=3;if(x+hw>124)x=124-hw;S(h,x,54,1);}
}
static void day_name(char *o,const wx_t *w,int i,bool big){if(i==0)strcpy(o,big?"TODAY":WX_DAY3[w->ddow[0]]);else strcpy(o,WX_DAY3[w->ddow[i]]);}
// a day's heading: today's in a bright band, the others plain
static void day_head(int x,int wd,const char *name,bool today){if(today){card(x,2,wd,9,1,1);S(name,x+wd/2-Sw(name)/2,4,0);}else S(name,x+wd/2-Sw(name)/2,4,1);}
// chance of rain or snow, with a little drop or flake in front
static void pop_draw(const wx_t *w,int i,int cx,int y){int p=w->dpop[i];int k=wx_kind(w->dcode[i]);if(p<0)p=0;
    if(p<10&&!wx_wet(k)){S("DRY",cx-Sw("DRY")/2,y,1);return;}
    char t[8];snprintf(t,sizeof t,"%d%%",p);bool snow=wx_cold_kind(k)||w->dmax[i]<0;int tw=Sw(t),x=cx-(tw+8)/2;
    glyph(snow?G_FLAKE5:G_DROP5,5,x,y,"pop icon");S(t,x+8,y,1);}
// 3 days: rows heading 2-10, sky 12-37, high 39-48, low 50-54, rain 56-60
static void page_3day(void){
    const wx_t *w=cw();if(!w){no_data("3");return;}
    int n=w->nd<3?w->nd:3;
    for(int i=0;i<n;i++){int x=3+i*41,cx=x+19;char t[16];
        day_name(t,w,i,true);day_head(x,39,t,i==0);
        art_icon(wx_kind(w->dcode[i]),true,cx,26,1,now+i*333);
        tstr(t,w->dmax[i]);J(t,cx-Jw(t,1)/2,39,1,1);
        char l[16],lo[12];tstr(lo,w->dmin[i]);snprintf(l,sizeof l,"LOW %s",lo);if(Sw(l)>36)snprintf(l,sizeof l,"L %s",lo);S(l,cx-Sw(l)/2,50,1);
        pop_draw(w,i,cx,56);}
}
// 5 days: rows heading 2-10, sky 12-30, high 32-36, the day's spread 39-47, low 49-53, rain 56-60
static void page_5day(void){
    const wx_t *w=cw();if(!w){no_data("5");return;}
    int n=w->nd<5?w->nd:5;float lo=1e9,hi=-1e9;for(int i=0;i<n;i++){if(w->dmin[i]<lo)lo=w->dmin[i];if(w->dmax[i]>hi)hi=w->dmax[i];}if(hi-lo<1)hi=lo+1;
    for(int i=0;i<n;i++){int x=4+i*24,cx=x+11;char t[16];
        day_name(t,w,i,false);day_head(x,22,t,i==0);
        art_icon(wx_kind(w->dcode[i]),true,cx,22,0,now+i*250);
        tstr(t,w->dmax[i]);S(t,cx-Sw(t)/2,32,1);
        // the day's spread on one scale for all five days
        int ya=39+(int)lroundf((hi-w->dmax[i])/(hi-lo)*8),yb=39+(int)lroundf((hi-w->dmin[i])/(hi-lo)*8);if(yb-ya<2)yb=ya+2;if(yb>47){yb=47;if(ya>45)ya=45;}
        GRP_BEGIN("day bar");box(cx-1,ya+1,3,yb-ya-1,1);hline(cx,cx,ya,1);hline(cx,cx,yb,1);GRP_END;
        tstr(t,w->dmin[i]);S(t,cx-Sw(t)/2,49,1);
        int p=w->dpop[i];if(p<0)p=0;snprintf(t,sizeof t,"%d%%",p);S(t,cx-Sw(t)/2,56,1);}
}
// warnings: the name as the weather office issued it, how serious and until when, then its own words rolling up
static uint32_t al_at,al_for_at;static char al_l[WRAP_MAX][40];static int al_n;static const char *al_for;static int al_for_i=-1;
static void page_alert(void){
    const alerts_t *al=cal();const wx_t *w=cw();if(!al||!w){page=P_NOW;return;}
    if(al_i>=al->n){al_i=0;al_at=now;}const alert_t *a=&al->a[al_i];
    char st[12]="";if(al->n>1)snprintf(st,sizeof st,"%d OF %d",al_i+1,al->n);title(al->n>1?"Warnings":"Warning",st);
    // the name in big letters on one line, or two; when even two won't hold it, in small capitals
    char l1[40],l2[40]="";bool small=false;snprintf(l1,sizeof l1,"%s",a->name);
    if(Jw(l1,1)>120){int cut=-1;for(int i=1;l1[i];i++)if(l1[i]==' '){char t[40];snprintf(t,sizeof t,"%.*s",i,l1);if(Jw(t,1)<=120)cut=i;}
        if(cut>0&&Jw(a->name+cut+1,1)<=120){snprintf(l2,sizeof l2,"%s",a->name+cut+1);l1[cut]=0;}else small=true;}
    int yi;
    if(small){char u[40];snprintf(u,sizeof u,"%s",a->name);upper(u);static char wl[WRAP_MAX][40];int wn;wrap_into(u,120,wl,&wn);if(wn>2)wn=2;for(int i=0;i<wn;i++)S(wl[i],4,14+i*8,1);yi=14+wn*8+2;}
    else{J(l1,4,13,1,1);if(l2[0])J(l2,4,25,1,1);yi=l2[0]?39:27;}
    // how serious (its colour) and until when, in the place's own time
    static const char *CW[4]={"","YELLOW","ORANGE","RED"};int sv=a->colour=='r'?3:a->colour=='o'?2:a->colour=='y'?1:0;
    char info[48],until[24]="";
    if(a->until){int32_t lm=a->until+w->utc_off/60;int dd=(int)((lm/1440)%7);int dow=(6+dd)%7;   // 2000-01-01 was a Saturday
        int32_t nowu=utc_min_now(SV.cur);char c[12];clock_str(c,(int)(((lm%1440)+1440)%1440));
        if(a->until-nowu<18*60)snprintf(until,sizeof until,"UNTIL %s",c);else snprintf(until,sizeof until,"UNTIL %s %s",WX_DAY3[dow],c);}
    snprintf(info,sizeof info,"%s%s%s",sv?CW[sv]:"",sv&&until[0]?"  ":"",until);if(!info[0])strcpy(info,"IN FORCE NOW");
    S(fit(info,120,false),4,yi,1);int yr=yi+8;hline(3,124,yr,1);
    // its words roll up slowly, then the next warning
    if(al_for!=a->text||al_for_i!=al_i||al_for_at!=AL_at[SV.cur]){wrap_into(a->text[0]?a->text:"NO DETAILS WERE GIVEN.",118,al_l,&al_n);al_for=a->text;al_for_i=al_i;al_for_at=AL_at[SV.cur];}
    int top=yr+3,rows=(61-top+2)/8,h=rows*8-1;int over=al_n*8-rows*8;if(over<0)over=0;   // whole lines only, so it never looks cut while it waits
    uint32_t t=now-al_at;int off=t<2500?0:(int)((t-2500)/90);if(off>over)off=over;
    uint32_t done_at=2500+(uint32_t)over*90+3000;if(al->n>1&&t>done_at){al_i=(al_i+1)%al->n;al_at=now;}
    else if(al->n==1&&t>done_at+1500)al_at=now;   // one warning: start its words again from the top
    clip_on(3,top,122,h);for(int i=0;i<al_n;i++){int y=top+i*8-off;if(y+7<top||y>=top+h)continue;S(al_l[i],4,y,1);}clip_off();
}
static const char *PAGE_NAME[P_N]={"NOW","TODAY","HOURS","3 DAYS","5 DAYS","WARNINGS"};
static const int PAGE_ORDER[P_N]={P_NOW,P_ALERT,P_TODAY,P_HOURS,P_3DAY,P_5DAY};   // the warnings page is only there while there's a warning
static int next_page(int p,int d){int k=0;for(int i=0;i<P_N;i++)if(PAGE_ORDER[i]==p)k=i;
    for(int n=0;n<P_N;n++){k=(k+d+P_N)%P_N;if(PAGE_ORDER[k]!=P_ALERT||cal())return PAGE_ORDER[k];}return P_NOW;}
static uint32_t toast_at;static char toast[40];
static void say(const char *s){snprintf(toast,sizeof toast,"%s",s);toast_at=now;}
static void draw_wx(void){
    if(page==P_ALERT&&!cal())page=P_NOW;   // the warning ended
    switch(page){case P_NOW:page_now();break;case P_TODAY:page_today();break;case P_HOURS:page_hours();break;case P_3DAY:page_3day();break;case P_ALERT:page_alert();break;default:page_5day();break;}
    // a short note (the page or place you switched to) shows in a bright band across the top for a moment
    if(toast_at&&now-toast_at<1300){box(2,2,124,10,0);card(3,2,122,8,1,1);const char *t=fit(toast,116,false);S(t,64-Sw(t)/2,3,0);}
}

// ---------------------------------------------------------------- menu
enum{M_PLACES,M_UNITS,M_CLOCK,M_SOUND,M_LIGHTS,M_BRIGHT,M_SHOW,M_ALERTS,M_SCREEN,M_WIFI,M_NOW,M_ABOUT,M_N};
static const char *MENU_N[M_N]={"Places","Units","Clock","Sound","Lights","Brightness","Light show","Warnings","Screen","Wi-Fi","Update now","About"};
static const char *MENU_H[M_N]={"Add, pick or remove places","Celsius or Fahrenheit","12 or 24 hour clock","Thunder, rain and clicks","The lights show the weather","How bright the lights are","Every sky, in the lights","Weather warnings, Canada and US","Dims after 2 minutes alone","Pick another network","Get the latest weather now","Who made it, where it's from"};
static char menu_v[M_N][24];
static void build_menu(void){static const char *B[3]={"Low","Medium","High"};
    snprintf(menu_v[M_PLACES],24,"%d",SV.np);strcpy(menu_v[M_UNITS],SV.f?"`F":"`C");strcpy(menu_v[M_CLOCK],SV.clock24?"24 hour":"12 hour");strcpy(menu_v[M_SOUND],SV.snd?"On":"Off");
    strcpy(menu_v[M_LIGHTS],SV.lights?"Off":"On");strcpy(menu_v[M_BRIGHT],B[SV.bright<3?SV.bright:1]);strcpy(menu_v[M_SCREEN],SV.dim?"Dims":"Bright");strcpy(menu_v[M_ALERTS],SV.noalerts?"Off":"On");
    snprintf(menu_v[M_WIFI],24,"%s",p_net()==NET_UP?wifi:"Not joined");menu_v[M_NOW][0]=0;menu_v[M_ABOUT][0]=0;menu_v[M_SHOW][0]=0;
    list_n=M_N;for(int i=0;i<M_N;i++){list_items[i]=MENU_N[i];list_vals[i]=menu_v[i];}}
static char pnames[MAXP+1][32];
static void build_list(void){
    if(scr==S_WIFI){list_n=0;for(int i=0;i<nnets&&i<12;i++){list_items[list_n]=nets[i].ssid;list_vals[list_n++]=NULL;}list_items[list_n]="Scan again";list_vals[list_n++]=NULL;}
    else if(scr==S_WHERE){static const char *L[3]={"Find me","Pick from a list","Type a town"};list_n=3;for(int i=0;i<3;i++){list_items[i]=L[i];list_vals[i]=NULL;}}
    else if(scr==S_GROUP){list_n=NGROUPS;for(int i=0;i<NGROUPS;i++){list_items[i]=GROUPS[i].group;list_vals[i]=NULL;}}
    else if(scr==S_SPOT){const group_t *g=&GROUPS[grp];list_n=g->n;for(int i=0;i<g->n;i++){list_items[i]=g->s[i].name;list_vals[i]=g->s[i].region;}}
    else if(scr==S_RESULTS){list_n=nfound;for(int i=0;i<nfound;i++){list_items[i]=found[i].name;static char rv[6][32];snprintf(rv[i],32,"%s",found[i].region[0]?found[i].region:found[i].cc);list_vals[i]=rv[i];}}
    else if(scr==S_PLACES){list_n=0;for(int i=0;i<SV.np;i++){snprintf(pnames[i],32,"%s",SV.pl[i].name);list_items[list_n]=pnames[i];list_vals[list_n++]=i==SV.cur?"showing":NULL;}if(SV.np<MAXP){list_items[list_n]="Add a place";list_vals[list_n++]=NULL;}}
    else if(scr==S_POPT){static const char *L[2]={"Show it","Remove it"};list_n=2;for(int i=0;i<2;i++){list_items[i]=L[i];list_vals[i]=NULL;}}
    else if(scr==S_MENU)build_menu();
}
static bool is_list(void){return scr==S_WIFI||scr==S_WHERE||scr==S_GROUP||scr==S_SPOT||scr==S_RESULTS||scr==S_PLACES||scr==S_POPT||scr==S_MENU;}
static int popt_i;static char about_l[WRAP_MAX][40];static int about_n,about_top;

static void choose(void){int i=sel;
    switch(scr){
    case S_WIFI:s_pick();if(i>=nnets){scan();return;}strcpy(wifi,nets[i].ssid);if(nets[i].open)join(wifi,"");else{pw[0]=0;keys(KB_PW);}break;
    case S_WHERE:s_pick();if(i==0)find_me();else if(i==1)go(S_GROUP,0);else{town[0]=0;keys(KB_TOWN);}break;
    case S_GROUP:s_pick();grp=i;go(S_SPOT,0);break;
    case S_SPOT:{s_pick();const spot_t *s=&GROUPS[grp].s[i];place_t p;memset(&p,0,sizeof p);snprintf(p.name,sizeof p.name,"%s",s->name);snprintf(p.region,sizeof p.region,"%s",s->region);snprintf(p.cc,sizeof p.cc,"%s",s->cc);p.lat=s->lat;p.lon=s->lon;add_place(&p);break;}
    case S_RESULTS:s_pick();add_place(&found[i]);break;
    case S_PLACES:s_pick();if(i>=SV.np){from_menu=true;go(S_WHERE,0);}else{popt_i=i;go(S_POPT,0);}break;
    case S_POPT:s_pick();if(i==0){SV.cur=popt_i;save();page=P_NOW;go(S_WX,0);if(!W_have[SV.cur])fetch(SV.cur);}
        else{remove_place(popt_i);if(!SV.np){from_menu=false;go(S_WHERE,0);}else go(S_PLACES,0);}break;
    case S_MENU:switch(i){
        case M_PLACES:s_pick();go(S_PLACES,SV.cur);break;
        case M_UNITS:SV.f^=1;SV.units_set=1;s_tick();break;
        case M_CLOCK:SV.clock24^=1;s_tick();break;
        case M_SOUND:SV.snd^=1;s_tick();if(!SV.snd)p_tone(0,0);break;
        case M_LIGHTS:SV.lights^=1;s_tick();break;
        case M_BRIGHT:SV.bright=(SV.bright+1)%3;s_tick();break;
        case M_SCREEN:SV.dim^=1;s_tick();break;
        case M_ALERTS:SV.noalerts^=1;s_tick();for(int q=0;q<MAXP;q++){AL_at[q]=AL_try[q]=0;AL[q].ok=false;}break;
        case M_WIFI:s_pick();from_menu=true;scan();break;
        case M_NOW:s_pick();if(SV.np){W_fails[SV.cur]=0;fetch(SV.cur);}page=P_NOW;go(S_WX,0);say(p_net()==NET_UP?"UPDATING":"NO WI-FI");break;
        case M_ABOUT:s_pick();about_top=0;go(S_ABOUT,0);break;
        case M_SHOW:s_pick();fx_i=0;fx_at=now;amb_at=0;next_strike=0;go(S_SHOW,0);break;}
        save();break;
    }
}

// ---------------------------------------------------------------- keyboard presses
static void type_key(void){int cols,ch;const char *chars=kchars(&cols,&ch);char c=chars[kb.i];
    if(kb.k==KB_PW){if(c==1){s_tick();caps=(caps+1)%3;int c2,h2;kb.i=strlen(kchars(&c2,&h2))-3;return;}
        if(c=='\b'){s_tick();int l=strlen(pw);if(l)pw[l-1]=0;return;}
        if(c=='\n'){if(strlen(pw)<8){s_oops();kb.bad=now;kb.msg="AT LEAST 8 CHARACTERS";}else{s_pick();join(wifi,pw);}return;}
        s_tick();int l=strlen(pw);if(l<63){pw[l]=c;pw[l+1]=0;}return;}
    int l=strlen(town);
    if(c=='\b'){s_tick();if(l)town[l-1]=0;town_changed();return;}
    if(c=='\n'){int real=0;for(int i=0;town[i];i++)if(isalpha((unsigned char)town[i]))real++;if(real<2){s_oops();kb.bad=now;kb.msg="TYPE AT LEAST 2 LETTERS";return;}s_pick();find_town();return;}
    s_tick();if(l<30){if(c==' '&&(l==0||town[l-1]==' '))return;town[l]=l==0||town[l-1]==' '||town[l-1]=='-'?toupper((unsigned char)c):c;town[l+1]=0;town_changed();}
}

// ---------------------------------------------------------------- buttons
static int idle_ms;static bool dimmed;
static void press(int k){
    idle_ms=0;if(dimmed){dimmed=false;p_contrast(0xFF);return;}   // the first press only wakes the screen
    int mv=k==K_U?-1:k==K_D?1:0;
    if(is_list()){build_list();int n=list_n;
        if(mv){if(n){sel=(sel+mv+n)%n;s_tick();}}
        else if(k==K_A){if(n)choose();}
        else if(k==K_B){s_back();
            if(scr==S_WIFI){if(from_menu){from_menu=false;go(S_MENU,M_WIFI);}else go(S_NOWIFI,0);}
            else if(scr==S_WHERE){if(SV.np){from_menu=false;go(S_PLACES,SV.np);}else go(S_LEAVE,0);}
            else if(scr==S_GROUP)go(S_WHERE,1);else if(scr==S_SPOT)go(S_GROUP,grp);else if(scr==S_RESULTS)keys(KB_TOWN);
            else if(scr==S_PLACES)go(S_MENU,M_PLACES);else if(scr==S_POPT)go(S_PLACES,popt_i);else if(scr==S_MENU){go(S_WX,0);}}
        return;}
    switch(scr){
    case S_TITLE:if(k==K_B){s_back();go(S_LEAVE,0);}else after_title();break;
    case S_JOIN:if(k==K_B){s_back();scan();}break;
    case S_SCAN:break;
    case S_NOWIFI:if(k==K_A){s_pick();char s[33],p[65];if(p_shared_wifi(s,p)&&!strcmp(s,wifi)&&!pw[0])join(s,p);else if(pw[0])join(wifi,pw);else scan();}else if(k==K_B){s_back();scan();}else if(mv){s_tick();scan();}break;
    case S_KEYS:{int cols,ch;const char *chars=kchars(&cols,&ch);int n=strlen(chars),c=cols;
        bool sg=kb.k==KB_TOWN&&nsug>0;int R=(n+c-1)/c;
        if(kb.i>=n&&!sg)kb.i=n-1;
        if(kb.i>=n){   // on the town names under the keys
            if(k==K_A){s_pick();add_place(&sug[sug_i<nsug?sug_i:0]);}
            else if(k==K_L||k==K_R){sug_i=(sug_i+(k==K_R?1:nsug-1))%nsug;s_tick();}
            else if(k==K_B){s_back();int l=strlen(town);if(l)town[l-1]=0;town_changed();kb.i=n-1;}
            else if(k==K_U){kb.i=(R-1)*c+sug_col;if(kb.i>n-1)kb.i=n-1;s_tick();}
            else if(k==K_D){kb.i=sug_col;s_tick();}
            break;}
        if(sg&&((k==K_D&&kb.i/c==R-1)||(k==K_U&&kb.i/c==0))){sug_col=kb.i%c;kb.i=n;s_tick();break;}
        if(k==K_A)type_key();
        else if(k==K_B){s_back();if(kb.k==KB_PW){int l=strlen(pw);if(l)pw[l-1]=0;else scan();}else{int l=strlen(town);if(l){town[l-1]=0;town_changed();}else go(S_WHERE,2);}}
        else if(k==K_L){kb.i=kb.i%c?kb.i-1:(kb.i+c-1<n-1?kb.i+c-1:n-1);s_tick();}
        else if(k==K_R){kb.i=(kb.i%c==c-1||kb.i==n-1)?kb.i-kb.i%c:kb.i+1;s_tick();}
        else{int y=kb.i/c,x=kb.i%c;do y=(y+mv+R)%R;while(y*c+x>=n);kb.i=y*c+x;s_tick();}
        break;}
    case S_FIND:if(k==K_B){s_back();job=J_NONE;keys(KB_TOWN);}break;
    case S_AUTO:if(k==K_B){s_back();job=J_NONE;go(S_WHERE,0);}break;
    case S_AUTOOK:if(k==K_A){s_pick();add_place(&autop);}else if(k==K_B){s_back();town[0]=0;keys(KB_TOWN);}break;
    case S_NOFIND:if(k==K_A){s_pick();if(sel==2)find_me();else if(sel==1)find_town();else keys(KB_TOWN);}else if(k==K_B){s_back();go(S_WHERE,sel==2?1:2);}break;
    case S_FULL:s_back();go(S_PLACES,0);break;
    case S_SHOW:if(k==K_B){s_back();go(S_MENU,M_SHOW);break;}
        {int d=(k==K_L||k==K_U)?-1:1;fx_i=(fx_i+d+NFX)%NFX;fx_at=now;amb_at=0;next_strike=0;strike_at=0;s_page();}break;
    case S_ABOUT:if(mv){about_top+=mv;if(about_top<0)about_top=0;if(about_top>about_n-6)about_top=about_n>6?about_n-6:0;s_tick();}else{s_back();go(S_MENU,M_ABOUT);}break;
    case S_LEAVE:if(k==K_A){save();p_leds((const uint8_t(*)[3])memset(LED,0,sizeof LED));p_tone(0,0);p_leave();}else if(k==K_B){s_back();if(SV.np)go(S_WX,0);else after_title();}break;
    case S_WX:
        if(k==K_A){s_pick();go(S_MENU,0);break;}
        if(k==K_B){s_back();go(S_LEAVE,0);break;}
        if(k==K_L||k==K_R){page=next_page(page,k==K_R?1:-1);s_page();amb_at=0;say(PAGE_NAME[page]);toast_at=now;al_at=now;al_i=0;break;}
        if(mv&&SV.np>1){SV.cur=(SV.cur+mv+SV.np)%SV.np;save();s_page();char t[40];snprintf(t,sizeof t,"%d OF %d  %s",SV.cur+1,SV.np,SV.pl[SV.cur].name);upper(t);say(fit(t,110,false));
            amb_at=0;next_strike=0;if(!W_have[SV.cur]||now-W_at[SV.cur]>REFRESH_MS)fetch(SV.cur);}
        break;
    }
}

// ---------------------------------------------------------------- drawing
static void wait_dots(int x,int y){for(int d=0;d<3;d++)if(((now/300)%4)>(uint32_t)d)box(x+d*4,y,2,2,1);}
static void draw(void){
    cls();
    switch(scr){
    case S_JOIN:title("Wi-Fi",NULL);{char l[48];snprintf(l,sizeof l,"JOINING %s",wifi);upper(l);Sm(fit(l,118,false),26,1);wait_dots(58,36);Sm("B  PICK ANOTHER",55,1);}break;
    case S_SCAN:title("Wi-Fi",NULL);Sm("LOOKING FOR NETWORKS",26,1);wait_dots(58,36);break;
    case S_WIFI:build_list();title("Wi-Fi",NULL);list_right=list_n>3?101:105;list(13,3,false);{int o=sel-1;if(o>list_n-3)o=list_n-3;if(o<0)o=0;for(int i=0;i<3&&o+i<nnets;i++){int r=nets[o+i].rssi;int bars=r>=-60?4:r>=-67?3:r>=-75?2:1;sig(list_n>3?105:109,13+i*14+3,bars,o+i==sel?0:1);}}
        Sm(sel<nnets&&nets[sel].open?"OPEN NETWORK, NO PASSWORD":nnets?"PICK YOUR NETWORK":"NO NETWORKS FOUND",55,1);break;
    case S_NOWIFI:{title("Wi-Fi",NULL);const char *why=join_fail==NET_NOPASS?"THE PASSWORD DIDN'T WORK":join_fail==NET_NONET?"CAN'T SEE THAT NETWORK":"COULDN'T JOIN";
        char l[48];snprintf(l,sizeof l,"%s",wifi);upper(l);Sm(fit(l,118,false),18,1);Sm(why,27,1);Sm("A  TRY AGAIN",42,1);Sm("B  PICK ANOTHER NETWORK",51,1);break;}
    case S_KEYS:{int cols,ch;const char *chars=kchars(&cols,&ch);int n=strlen(chars);char label[48],val[80];
        if(kb.k==KB_PW){char nm[40];snprintf(nm,sizeof nm,"%s",wifi);snprintf(label,sizeof label,"PASSWORD FOR %s",fit(nm,60,false));upper(label);int l=strlen(pw);memset(val,'*',l);val[l]=0;}
        else{strcpy(label,"TYPE A TOWN OR CITY");strcpy(val,town);}
        if(kb.bad&&now-kb.bad<2200){card(2,2,124,18,1,1);Sm(kb.msg,8,0);}
        else{S(fit(label,120,false),4,2,1);card(2,9,124,11,0,1);int l=strlen(val);int keep=kb.k==KB_PW?16:19;const char *t=l>keep?val+l-keep:val;int e=kb.k==KB_PW?mono(t,5,12,1,-1):S(t,5,12,1);if((now/500)&1)box(e+1,17,5,1,1);}
        int cw2=124/cols,x0=2+((124-cw2*cols)>>1);int y0=kb.k==KB_PW?22:23;for(int i=0;i<n;i++)key_draw(chars[i],x0+(i%cols)*cw2,y0+(i/cols)*ch,cw2,ch,i==kb.i);
        if(kb.k==KB_TOWN){   // town names that fit what you've typed, under the keys
            if(nsug>0){bool on=kb.i>=n;const place_t *q=&sug[sug_i<nsug?sug_i:0];char more[8]="";if(nsug>1)snprintf(more,sizeof more,"%d/%d",sug_i+1,nsug);int mw=more[0]?Sw(more)+4:0;
                // the town and its province or state, or its country if that's too long, or just the town
                char t[64];snprintf(t,sizeof t,"%s, %s",q->name,q->region[0]?q->region:q->cc);upper(t);
                if(Sw(t)>114-mw&&q->cc[0]){snprintf(t,sizeof t,"%s, %s",q->name,q->cc);upper(t);}
                GRP_BEGIN("ideas");if(on)sel1(3,54,121,8);S(fit(t,114-mw,false),6,56,on?0:1);if(more[0])Sr(more,121,56,on?0:1);GRP_END;}
            else if(sug_due||job==J_SUGGEST)wait_dots(58,57);
            else if(sug_done)Sm("NO TOWNS BY THAT NAME YET",56,1);
            else if(town_letters()<3)Sm("TOWNS SHOW AFTER 3 LETTERS",56,1);}
        break;}
    case S_WHERE:build_list();title("Where?",NULL);list(13,3,false);
        {static const char *HH[3]={"A GUESS FROM YOUR INTERNET","CITIES ALL OVER THE WORLD","ANY TOWN, ANYWHERE"};Sm(HH[sel<3?sel:0],55,1);}break;
    case S_GROUP:build_list();title("Pick from a list",NULL);list(13,3,false);Sm("TYPE A TOWN TO FIND OTHERS",55,1);break;
    case S_SPOT:build_list();title(GROUPS[grp].group,NULL);list(13,3,false);{char r[40];snprintf(r,sizeof r,"%s",GROUPS[grp].s[sel].region);upper(r);Sm(r,55,1);}break;
    case S_RESULTS:build_list();title("Which one?",NULL);list(13,3,true);{char r[48];snprintf(r,sizeof r,"%s%s%s",found[sel].region,found[sel].region[0]&&found[sel].cc[0]?"  ":"",found[sel].cc);upper(r);Sm(fit(r,120,false),55,1);}break;
    case S_FIND:{title("Searching",NULL);char l[48];snprintf(l,sizeof l,"LOOKING FOR %s",town);upper(l);Sm(fit(l,118,false),26,1);wait_dots(58,36);break;}
    case S_AUTO:title("Find me",NULL);Sm("ASKING THE INTERNET",22,1);Sm("WHERE YOU ARE",30,1);wait_dots(58,40);break;
    case S_AUTOOK:{title("Is this you?",NULL);char l[48];snprintf(l,sizeof l,"%s",autop.name);J(fit(l,118,true),64-Jw(fit(l,118,true),1)/2,17,1,1);
        snprintf(l,sizeof l,"%s%s%s",autop.region,autop.region[0]&&autop.cc[0]?" ":"",autop.cc);upper(l);Sm(fit(l,118,false),31,1);
        Sm("IT CAN BE A FEW TOWNS OFF",40,1);Sm("A  USE IT     B  TYPE MY TOWN",55,1);break;}
    case S_NOFIND:{title(sel==2?"Find me":"Searching",NULL);
        if(sel==2){Sm("COULDN'T FIND YOU",22,1);Sm("A  TRY AGAIN",42,1);Sm("B  PICK FROM A LIST",51,1);}
        else{char l[48];snprintf(l,sizeof l,"%s",town);upper(l);Sm(fit(l,118,false),18,1);Sm(kb.msg?kb.msg:"",27,1);Sm(sel==1?"A  TRY AGAIN":"A  TYPE IT AGAIN",42,1);Sm("B  BACK",51,1);}break;}
    case S_FULL:title("Places",NULL);Sm("YOU HAVE 6 PLACES ALREADY",22,1);Sm("REMOVE ONE TO ADD ANOTHER",30,1);Sm("ANY BUTTON  BACK",52,1);break;
    case S_PLACES:build_list();title("Places",NULL);list(13,3,true);Sm(sel<SV.np?"A  SHOW OR REMOVE":"UP TO 6. UP AND DOWN SWITCH",55,1);break;
    case S_POPT:{build_list();char nm[40];snprintf(nm,sizeof nm,"%s",SV.pl[popt_i].name);title(fit(nm,118,true),NULL);list(13,2,false);
        char r[48];snprintf(r,sizeof r,"%s%s%s",SV.pl[popt_i].region,SV.pl[popt_i].region[0]&&SV.pl[popt_i].cc[0]?" ":"",SV.pl[popt_i].cc);upper(r);Sm(fit(r,118,false),46,1);break;}
    case S_MENU:build_list();title("Settings",NULL);list(13,3,true);{char h[64];snprintf(h,sizeof h,"%s",MENU_H[sel<M_N?sel:0]);upper(h);Sm(fit(h,120,false),55,1);}break;
    case S_ABOUT:{title("About",NULL);
        if(!about_n){char t[1000];snprintf(t,sizeof t,"NIMBUS %s BY JAY CHUGSTEIN. WEATHER DATA BY OPEN-METEO.COM (CC BY 4.0). TOWN SEARCH BY OPEN-METEO, WITH PLACE NAMES FROM GEONAMES.ORG (CC BY 4.0). FIND ME ASKS IPAPI.CO, IPWHO.IS OR IP-API.COM WHERE YOUR INTERNET ADDRESS IS, SO IT CAN BE A FEW TOWNS OFF. AIR QUALITY BY OPEN-METEO.COM: CONTAINS MODIFIED COPERNICUS ATMOSPHERE MONITORING SERVICE INFORMATION 2027 (CAMS ENSEMBLE). NEITHER THE EUROPEAN COMMISSION NOR ECMWF IS RESPONSIBLE FOR ANY USE OF IT. WARNINGS IN CANADA: DATA SOURCE: ENVIRONMENT AND CLIMATE CHANGE CANADA. WARNINGS IN THE US: THE NATIONAL WEATHER SERVICE. NIMBUS ISN'T ENDORSED BY ANY OF THEM. YOUR PLACES, SETTINGS AND THE LAST FORECAST STAY ON YOUR POOM.",VERSION);
            wrap_into(t,114,about_l,&about_n);}
        int top=about_top;if(top>about_n-6)top=about_n-6;if(top<0)top=0;
        for(int i=0;i<6&&top+i<about_n;i++)S(about_l[top+i],4,14+i*8,1);
        if(top>0){GRP_BEGIN("up");dot(123,14,1);hline(122,124,15,1);GRP_END;}if(top+6<about_n){GRP_BEGIN("down");hline(122,124,57,1);dot(123,58,1);GRP_END;}
        break;}
    case S_TITLE:art_title(in(),first_run);break;
    case S_SHOW:{const fx_t *f=&FX[fx_i];char n[12];snprintf(n,sizeof n,"%d OF %d",fx_i+1,NFX);title("Light show",n);
        art_icon(f->kind,f->day,64,29,1,now);
        GRP_BEGIN("left");for(int i=0;i<4;i++)line(9+i,29-i,9+i,29+i,1);GRP_END;GRP_BEGIN("right");for(int i=0;i<4;i++)line(118-i,29-i,118-i,29+i,1);GRP_END;
        Jm(f->name,44,1,1);
        if(flash_level()>=3)xbox(2,2,124,60);
        break;}
    case S_LEAVE:title("Leave?",NULL);Sm("BACK TO THE POOM'S MENU",24,1);Sm("A  LEAVE     B  STAY",48,1);break;
    case S_WX:if(!SV.np){go(S_WHERE,0);break;}draw_wx();break;
    }
    frame_border();
    p_show(fb);
}

// ---------------------------------------------------------------- the frame
static uint8_t prev_keys;static int hold_ms,chord_ms;static uint32_t last;
static void after_title(void){if(SV.np){page=P_NOW;go(S_WX,0);}else if(p_net()==NET_UP)go(S_WHERE,0);else if(title_saved)go(S_JOIN,0);else scan();}
void ui_start(void){
    now=p_ms();last=now;
    memset(W_have,0,sizeof W_have);memset(W_old,0,sizeof W_old);memset(W_fails,0,sizeof W_fails);memset(W_try,0,sizeof W_try);memset(W_at,0,sizeof W_at);
    for(int q=0;q<MAXP;q++)extras_reset(q);al_at=0;al_i=0;al_for=NULL;al_for_i=-1;
    job=J_NONE;page=P_NOW;from_menu=false;next_strike=strike_at=0;thunder_due=false;qn=qi=0;amb_at=0;
    dimmed=false;idle_ms=0;toast_at=0;pw[0]=0;nnets=0;prev_keys=0;hold_ms=chord_ms=0;wifi[0]=0;rejoin_at=0;
    if(!load())defaults();
    first_run=!SV.np;
    if(SV.np&&p_load("wx",&W[SV.cur],sizeof(wx_t))&&W[SV.cur].ok){W_have[SV.cur]=true;W_old[SV.cur]=true;}
    // the title plays while the saved Wi-Fi joins
    char s[33],p[65];if(p_shared_wifi(s,p)){strcpy(wifi,s);p_join(s,p);title_saved=true;}else title_saved=false;
    go(S_TITLE,0);
}
void ui_frame(void){
    now=p_ms();int dt=now-last;last=now;if(dt<0||dt>500)dt=33;
    // buttons
    uint8_t b=p_keys(),edge=b&~prev_keys;prev_keys=b;
    static const uint8_t KB[6]={K_U,K_D,K_L,K_R,K_A,K_B};
    for(int i=0;i<6;i++)if(edge&KB[i]){hold_ms=0;press(KB[i]);}
    int held=-1;for(int i=0;i<4;i++)if(b&KB[i])held=i;
    if(held>=0){hold_ms+=dt;if(hold_ms>550&&scr==S_KEYS){static int rep_acc;rep_acc+=dt;if(rep_acc>150){rep_acc=0;press(KB[held]);}}}
    if((b&(K_L|K_A|K_B))==(K_L|K_A|K_B)){chord_ms+=dt;if(chord_ms>1500&&chord_ms-dt<=1500)save();if(chord_ms>3000)p_leave();}else chord_ms=0;   // Left + A + B: the POOM's way out
    // the title moves on by itself, except on the very first start, which waits for A
    if(scr==S_TITLE&&!first_run&&in()>=TITLE_MS)after_title();
    if(scr==S_SHOW&&now-fx_at>=6500){fx_i=(fx_i+1)%NFX;fx_at=now;amb_at=0;next_strike=0;strike_at=0;}   // the light show moves on by itself
    // Wi-Fi
    int ns=p_net();
    if(scr==S_JOIN){if(ns==NET_UP){char s[33],p2[65];if(pw[0]&&(!p_shared_wifi(s,p2)||strcmp(s,wifi)||strcmp(p2,pw)))p_shared_wifi_set(wifi,pw);   // a network that works goes in the POOM's own settings
            memset(pw,0,sizeof pw);s_ready();if(from_menu){from_menu=false;go(S_MENU,M_WIFI);}else if(SV.np){page=P_NOW;go(S_WX,0);}else go(S_WHERE,0);}
        else if(ns==NET_FAILED||ns==NET_NOPASS||ns==NET_NONET){join_fail=ns;s_oops();go(S_NOWIFI,0);}}
    if(scr==S_SCAN){int n=p_scan_done(nets,16);if(n>=0){nnets=n;go(S_WIFI,0);}}
    if(scr==S_KEYS&&kb.k==KB_TOWN&&sug_due&&now>=sug_due&&job==J_NONE&&p_net()==NET_UP){char u[WX_URL_MAX];wx_url_search(u,town);p_get(u);job=J_SUGGEST;snprintf(sug_q,sizeof sug_q,"%s",town);sug_due=0;}
    job_poll();keep_fresh();keep_wifi();storm_tick();ambience();sound_tick();
    // the screen dims when nobody's touched it for 2 minutes (an OLED can burn in); it never goes off
    if(SV.dim&&scr==S_WX){idle_ms+=dt;if(!dimmed&&idle_ms>120000){dimmed=true;p_contrast(0x08);}}
    else if(dimmed){dimmed=false;p_contrast(0xFF);}
    lights();draw();
}
#ifdef UI_TEST
void ui_test_add(const place_t *p){add_place(p);}   // tests only: add a place without pressing through the menus
#endif
