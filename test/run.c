// NIMBUS tests on a computer: made-up weather in the weather service's own shape, pressed buttons, and pictures of every screen.
//   run shots <dir>       every page for many kinds of weather and places -> <dir>/*.pgm
//   run clip <out.raw> <out.snd>   the clip: frames (1024 screen bytes + 27 light bytes) at 30 a second, and the notes played
//   run fuzz <seed> <minutes>      random buttons and network trouble, looking for crashes
#include "host.h"
#include "ui.h"
#include "wx.h"
void ui_test_add(const place_t *p);
#include "wx.h"
#include "gfx.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ---------------------------------------------------------------- made-up weather
typedef struct{const char *name;int code,isday;float temp,feels,wind,gust;int hum;int y,mo,d,h,mi;int dcode[6];float dmax[6],dmin[6];int dpop[6];int rise,set;float uv;int hcode;int utc;}scen_t;
static scen_t SC;
static int http_code=200;static bool web_dead,auto_dead[3],bad_json,by_place,toronto_guess;
static char *json_forecast(const scen_t *s){
    static char ob[60000];char *o=ob;int n=0;
    n+=sprintf(o+n,"{\"latitude\":44.75,\"longitude\":-79.875,\"generationtime_ms\":0.3,\"utc_offset_seconds\":%d,\"timezone\":\"America/Toronto\",\"timezone_abbreviation\":\"GMT-5\",\"elevation\":180.0,",s->utc);
    n+=sprintf(o+n,"\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\",\"temperature_2m\":\"\\u00b0C\"},");
    n+=sprintf(o+n,"\"current\":{\"time\":\"%04d-%02d-%02dT%02d:%02d\",\"interval\":900,\"temperature_2m\":%.1f,\"apparent_temperature\":%.1f,\"relative_humidity_2m\":%d,\"is_day\":%d,\"weather_code\":%d,\"wind_speed_10m\":%.1f,\"wind_direction_10m\":%d,\"wind_gusts_10m\":%.1f,\"precipitation\":0.0},",
        s->y,s->mo,s->d,s->h,s->mi,s->temp,s->feels,s->hum,s->isday,s->code,s->wind,300,s->gust);
    // hours: 6 days from midnight
    n+=sprintf(o+n,"\"hourly_units\":{\"time\":\"iso8601\"},\"hourly\":{\"time\":[");
    static const int DM[13]={0,31,28,31,30,31,30,31,31,30,31,30,31};
    int y=s->y,mo=s->mo,d=s->d;int Y[6],M[6],D[6];for(int i=0;i<6;i++){Y[i]=y;M[i]=mo;D[i]=d;if(++d>DM[mo]){d=1;if(++mo>12){mo=1;y++;}}}
    int H0=s->h,HN_=25;   // forecast_hours=25: from this hour on
    for(int j=0;j<HN_;j++){int i=H0+j;n+=sprintf(o+n,"%s\"%04d-%02d-%02dT%02d:00\"",j?",":"",Y[i/24],M[i/24],D[i/24],i%24);}
    n+=sprintf(o+n,"],\"temperature_2m\":[");for(int i=H0;i<H0+HN_;i++){int dd=i/24,h=i%24;float mid=(s->dmax[dd]+s->dmin[dd])/2,amp=(s->dmax[dd]-s->dmin[dd])/2;float v=mid-amp*cosf((h-3)/24.f*6.2832f);if(dd==0&&abs(h-s->h)<1)v=s->temp;n+=sprintf(o+n,"%s%.1f",i>H0?",":"",v);}
    n+=sprintf(o+n,"],\"weather_code\":[");for(int i=H0;i<H0+HN_;i++)n+=sprintf(o+n,"%s%d",i>H0?",":"",i/24==0?(s->hcode>=0&&i%24>s->h+5?s->hcode:s->code):s->dcode[i/24]);
    n+=sprintf(o+n,"],\"precipitation_probability\":[");for(int i=H0;i<H0+HN_;i++){int p=s->dpop[i/24];p=p*(50+(i*37%50))/100;n+=sprintf(o+n,"%s%d",i>H0?",":"",p);}
    n+=sprintf(o+n,"],\"is_day\":[");for(int i=H0;i<H0+HN_;i++){int h=i%24,m=h*60;n+=sprintf(o+n,"%s%d",i>H0?",":"",s->rise>=0?(m>=s->rise&&m<s->set):s->isday);}
    n+=sprintf(o+n,"]},\"daily_units\":{\"time\":\"iso8601\"},\"daily\":{\"time\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s\"%04d-%02d-%02d\"",i?",":"",Y[i],M[i],D[i]);
    n+=sprintf(o+n,"],\"weather_code\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%d",i?",":"",s->dcode[i]);
    n+=sprintf(o+n,"],\"temperature_2m_max\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%.1f",i?",":"",s->dmax[i]);
    n+=sprintf(o+n,"],\"temperature_2m_min\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%.1f",i?",":"",s->dmin[i]);
    n+=sprintf(o+n,"],\"precipitation_probability_max\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%d",i?",":"",s->dpop[i]);
    n+=sprintf(o+n,"],\"sunrise\":[");for(int i=0;i<6;i++){if(s->rise<0)n+=sprintf(o+n,"%s\"%04d-%02d-%02dT00:00\"",i?",":"",Y[i],M[i],D[i]);else n+=sprintf(o+n,"%s\"%04d-%02d-%02dT%02d:%02d\"",i?",":"",Y[i],M[i],D[i],s->rise/60,(s->rise%60+i)%60);}
    n+=sprintf(o+n,"],\"sunset\":[");for(int i=0;i<6;i++){if(s->rise<0)n+=sprintf(o+n,"%s\"%04d-%02d-%02dT00:00\"",i?",":"",Y[i],M[i],D[i]);else n+=sprintf(o+n,"%s\"%04d-%02d-%02dT%02d:%02d\"",i?",":"",Y[i],M[i],D[i],s->set/60,(s->set%60+i)%60);}
    n+=sprintf(o+n,"],\"uv_index_max\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%.2f",i?",":"",s->uv);
    n+=sprintf(o+n,"],\"wind_speed_10m_max\":[");for(int i=0;i<6;i++)n+=sprintf(o+n,"%s%.1f",i?",":"",s->wind+i*2);
    n+=sprintf(o+n,"]}}");
    return strdup(o);
}
static void v_snow(scen_t*s);static void v_thunder(scen_t*s);static void v_hot(scen_t*s);static void v_rain(scen_t*s);static void v_fog(scen_t*s);static void v_clearnight(scen_t*s);static scen_t base(void);
char *H_answer(const char *url,int *code){
    *code=http_code;
    if(strstr(url,"api.open-meteo.com/v1/forecast")){if(web_dead)return NULL;if(bad_json)return strdup("{\"error\":true,\"reason\":\"Cannot initialize WeatherVariable from invalid String value\"}");
        if(by_place){const char *la=strstr(url,"latitude=");float lat=la?atof(la+9):0;scen_t s=base();
            if(lat>43&&lat<44)v_snow(&s);else if(lat>25&&lat<26)v_thunder(&s);else if(lat>33&&lat<34)v_hot(&s);else if(lat>49&&lat<50)v_rain(&s);else if(lat>51&&lat<52)v_fog(&s);else if(lat>64&&lat<65)v_clearnight(&s);
            return json_forecast(&s);}
        return json_forecast(&SC);}
    if(strstr(url,"geocoding-api")){*code=200;if(web_dead)return NULL;
        if(strstr(url,"name=Penetanguishene"))return strdup("{\"results\":[{\"id\":6100832,\"name\":\"Penetanguishene\",\"latitude\":44.76681,\"longitude\":-79.93286,\"elevation\":180.0,\"feature_code\":\"PPL\",\"country_code\":\"CA\",\"admin1_id\":6093943,\"timezone\":\"America/Toronto\",\"population\":8962,\"country_id\":6251999,\"country\":\"Canada\",\"admin1\":\"Ontario\"}],\"generationtime_ms\":0.6}");
        if(strstr(url,"name=Penet"))return strdup("{\"results\":[{\"name\":\"Penetanguishene\",\"latitude\":44.76681,\"longitude\":-79.93286,\"country_code\":\"CA\",\"country\":\"Canada\",\"admin1\":\"Ontario\"}]}");
        if(strstr(url,"name=Pene&"))return strdup("{\"results\":[{\"name\":\"Penedo\",\"latitude\":-10.29,\"longitude\":-36.58,\"country_code\":\"BR\",\"country\":\"Brazil\",\"admin1\":\"Alagoas\"},{\"name\":\"Penetanguishene\",\"latitude\":44.76681,\"longitude\":-79.93286,\"country_code\":\"CA\",\"country\":\"Canada\",\"admin1\":\"Ontario\"}]}");
        if(strstr(url,"name=Pen&"))return strdup("{\"results\":[{\"name\":\"Pensacola\",\"latitude\":30.42,\"longitude\":-87.22,\"country_code\":\"US\",\"admin1\":\"Florida\"},{\"name\":\"Penrith\",\"latitude\":-33.75,\"longitude\":150.69,\"country_code\":\"AU\",\"admin1\":\"New South Wales\"},{\"name\":\"Penticton\",\"latitude\":49.48,\"longitude\":-119.59,\"country_code\":\"CA\",\"admin1\":\"British Columbia\"},{\"name\":\"Penetanguishene\",\"latitude\":44.76681,\"longitude\":-79.93286,\"country_code\":\"CA\",\"country\":\"Canada\",\"admin1\":\"Ontario\"}]}");
        if(strstr(url,"name=Hali"))return strdup("{\"results\":[{\"name\":\"Halifax\",\"latitude\":44.65,\"longitude\":-63.58,\"country_code\":\"CA\",\"admin1\":\"Nova Scotia\"},{\"name\":\"Halifax\",\"latitude\":53.72,\"longitude\":-1.86,\"country_code\":\"GB\",\"admin1\":\"England\"},{\"name\":\"Haliburton\",\"latitude\":45.05,\"longitude\":-78.51,\"country_code\":\"CA\",\"admin1\":\"Ontario\"}]}");
        if(strstr(url,"name=London"))return strdup("{\"results\":[{\"name\":\"London\",\"latitude\":51.50853,\"longitude\":-0.12574,\"country_code\":\"GB\",\"country\":\"United Kingdom\",\"admin1\":\"England\"},{\"name\":\"London\",\"latitude\":42.98339,\"longitude\":-81.23304,\"country_code\":\"CA\",\"country\":\"Canada\",\"admin1\":\"Ontario\"},{\"name\":\"London\",\"latitude\":37.12898,\"longitude\":-84.08326,\"country_code\":\"US\",\"admin1\":\"Kentucky\"},{\"name\":\"London\",\"latitude\":39.88645,\"longitude\":-83.44825,\"country_code\":\"US\",\"admin1\":\"Ohio\"}]}");
        if(strstr(url,"name=Montr"))return strdup("{\"results\":[{\"name\":\"Montr\\u00e9al\",\"latitude\":45.50884,\"longitude\":-73.58781,\"country_code\":\"CA\",\"admin1\":\"Qu\\u00e9bec\"}]}");
        if(strstr(url,"name=Whang"))return strdup("{\"results\":[{\"name\":\"Whang\\u0101rei\",\"latitude\":-35.72517,\"longitude\":174.32391,\"country_code\":\"NZ\",\"admin1\":\"Northland\"}]}");
        if(strstr(url,"name=Llanfair"))return strdup("{\"results\":[{\"name\":\"Llanfairpwllgwyngyllgogerychwyrndrobwllllantysiliogogogoch\",\"latitude\":53.2236,\"longitude\":-4.1957,\"country_code\":\"GB\",\"admin1\":\"Wales\"}]}");
        return strdup("{\"generationtime_ms\":0.4}");}
    if(strstr(url,"ipapi.co")){if(auto_dead[0]||web_dead)return NULL;if(toronto_guess)return strdup("{\"ip\":\"203.0.113.9\",\"city\":\"Toronto\",\"region\":\"Ontario\",\"country_code\":\"CA\",\"latitude\":43.65,\"longitude\":-79.38}");return strdup("{\"ip\":\"203.0.113.9\",\"city\":\"Midland\",\"region\":\"Ontario\",\"country_code\":\"CA\",\"latitude\":44.75,\"longitude\":-79.89}");}
    if(strstr(url,"ipwho.is")){if(auto_dead[1]||web_dead)return NULL;return strdup("{\"success\":true,\"city\":\"Midland\",\"region\":\"Ontario\",\"country_code\":\"CA\",\"latitude\":44.75,\"longitude\":-79.89}");}
    if(strstr(url,"ip-api.com")){if(auto_dead[2]||web_dead)return NULL;return strdup("{\"status\":\"success\",\"city\":\"Midland\",\"regionName\":\"Ontario\",\"countryCode\":\"CA\",\"lat\":44.75,\"lon\":-79.89}");}
    return NULL;
}

// ---------------------------------------------------------------- weather to try
static scen_t base(void){scen_t s={"",3,1,-4,-9,18,32,78,2026,12,30,9,15,{3,71,73,3,2,0},{-2,-5,-8,-3,1,2},{-9,-12,-15,-9,-6,-4},{20,80,70,10,0,0},7*60+49,16*60+52,1.2f,-1,-18000};return s;}
typedef struct{const char *tag;void(*f)(scen_t*);}var_t;
static void v_clear(scen_t*s){s->code=0;s->temp=-12;s->feels=-19;s->dcode[0]=0;}
static void v_clearnight(scen_t*s){s->code=0;s->isday=0;s->h=22;s->mi=40;s->temp=-17;s->feels=-25;s->wind=9;s->gust=15;s->dcode[0]=0;}
static void v_partly(scen_t*s){s->code=2;s->temp=8;s->feels=6;s->dcode[0]=2;s->dmax[0]=11;s->dmin[0]=2;}
static void v_cloudy(scen_t*s){s->code=3;}
static void v_fog(scen_t*s){s->code=45;s->temp=2;s->feels=0;s->wind=4;s->gust=8;s->dcode[0]=45;s->dmax[0]=6;s->dmin[1]=-1;s->dmax[1]=7;}
static void v_drizzle(scen_t*s){s->code=53;s->temp=6;s->feels=4;s->dcode[0]=53;s->dmax[0]=8;}
static void v_rain(scen_t*s){s->code=63;s->temp=11;s->feels=9;s->dcode[0]=63;s->dmax[0]=13;s->dmin[0]=7;s->dpop[0]=90;s->dcode[1]=61;s->dcode[2]=2;s->dmax[1]=12;s->dmin[1]=6;s->dmax[2]=14;s->dmin[2]=7;}
static void v_heavy(scen_t*s){s->code=82;s->temp=17;s->feels=17;s->wind=35;s->gust=62;s->dcode[0]=82;s->dmax[0]=19;s->dpop[0]=100;}
static void v_frz(scen_t*s){s->code=67;s->temp=-1;s->feels=-6;s->dcode[0]=67;s->dmax[0]=0;}
static void v_snow(scen_t*s){s->code=73;s->temp=-6;s->feels=-13;s->dcode[0]=73;}
static void v_blizzard(scen_t*s){s->code=75;s->temp=-14;s->feels=-27;s->wind=48;s->gust=80;s->dcode[0]=75;s->dpop[0]=100;}
static void v_thunder(scen_t*s){s->code=95;s->temp=27;s->feels=33;s->hum=85;s->wind=22;s->gust=55;s->h=16;s->mo=7;s->d=14;s->dcode[0]=95;s->dmax[0]=31;s->dmin[0]=19;s->dmax[1]=24;s->dmin[1]=15;s->dmax[2]=26;s->dmin[2]=16;s->dcode[1]=2;s->dcode[2]=0;s->uv=8;s->rise=5*60+51;s->set=20*60+58;}
static void v_hail(scen_t*s){v_thunder(s);s->code=99;s->dcode[0]=99;}
static void v_hot(scen_t*s){s->code=0;s->temp=36;s->feels=41;s->hum=40;s->h=15;s->mo=8;s->d=3;s->dcode[0]=0;for(int i=0;i<6;i++){s->dmax[i]=37-i;s->dmin[i]=24-i;s->dpop[i]=0;s->dcode[i]=0;}s->uv=10;s->rise=6*60+10;s->set=20*60+30;}
static void v_polar(scen_t*s){s->code=71;s->isday=0;s->h=12;s->temp=-31;s->feels=-44;s->rise=-1;s->dcode[0]=71;for(int i=0;i<6;i++){s->dmax[i]=-28-i;s->dmin[i]=-35-i;}}
static void v_warmup(scen_t*s){s->code=2;s->temp=-8;s->dmax[0]=-6;s->dmax[1]=4;s->dmin[1]=-2;s->dcode[1]=61;}
static void v_long(scen_t*s){s->code=81;s->temp=-0.4f;s->feels=-0.6f;s->dmax[0]=-0.4f;s->dmin[0]=-0.5f;}
static const var_t VAR[]={{"clear",v_clear},{"clearnight",v_clearnight},{"partly",v_partly},{"cloudy",v_cloudy},{"fog",v_fog},{"drizzle",v_drizzle},{"rain",v_rain},{"heavy",v_heavy},
    {"freezing",v_frz},{"snow",v_snow},{"blizzard",v_blizzard},{"thunder",v_thunder},{"hail",v_hail},{"hot",v_hot},{"polar",v_polar},{"warmup",v_warmup},{"zero",v_long}};
#define NVAR (int)(sizeof VAR/sizeof*VAR)

// ---------------------------------------------------------------- driving it
static FILE *rec;static int frames;
static void frame(void){ui_frame();if(rec){fwrite(H_fb,1,1024,rec);fwrite(H_led,1,27,rec);}frames++;}
static void wait(int ms){for(int t=0;t<ms;t+=33){H_now+=33;frame();}}
static void tap(uint8_t k){H_keys=k;H_now+=33;frame();H_now+=33;frame();H_keys=0;wait(100);}
static void tapn(uint8_t k,int n,int gap){for(int i=0;i<n;i++){tap(k);wait(gap);}}
static void dump(const char *dir,const char *name){char p[300];snprintf(p,sizeof p,"%s/%s.pgm",dir,name);FILE *f=fopen(p,"wb");fprintf(f,"P5 128 64 255\n");
    for(int y=0;y<64;y++)for(int x=0;x<128;x++)fputc(H_fb[(y>>3)*128+x]>>(y&7)&1?255:0,f);fclose(f);
    snprintf(p,sizeof p,"%s/%s.led",dir,name);f=fopen(p,"wb");fwrite(H_led,1,27,f);fclose(f);}
// edge check: the border round the screen is whole, and nothing comes within 1 pixel of it
static int edge_bad(void){int n=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool lit=H_fb[(y>>3)*128+x]>>(y&7)&1;
    bool ring=x==0||x==127||y==0||y==63,gap=!ring&&(x==1||x==126||y==1||y==62);if((ring&&!lit)||(gap&&lit))n++;}return n;}
// touch check: no two separate things (texts, lines, icons, boxes, the border) have pixels side by side or corner to corner,
// and no dark letter on a highlight reaches the highlight's edge
static int edge_total;static char edge_where[4000];
static int touch_total;static char touch_where[20000];
static void check_touch(const char *name){
    if(gfx_flipped)return;   // a lightning flash flips the whole screen for a moment
    char seen[64][60];int ns=0;
    for(int y=0;y<64;y++)for(int x=0;x<128;x++){
        bool lit=H_fb[(y>>3)*128+x]>>(y&7)&1;int a=gfx_own[y][x],c=gfx_clr[y][x];
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){if(!dx&&!dy)continue;int X=x+dx,Y=y+dy;if(X<0||Y<0||X>127||Y>63)continue;
            bool l2=H_fb[(Y>>3)*128+X]>>(Y&7)&1;char pr[60]="";
            if(lit&&l2&&a&&gfx_own[Y][X]&&gfx_own[Y][X]!=a&&a<gfx_own[Y][X])snprintf(pr,60,"%.24s~%.24s",gfx_desc[a],gfx_desc[gfx_own[Y][X]]);
            else if(!lit&&!l2&&c&&gfx_desc[c][0]=='"'&&gfx_clr[Y][X]!=c&&!(gfx_own[Y][X]))snprintf(pr,60,"%.24s~edge of its box",gfx_desc[c]);
            if(pr[0]){bool dup=false;for(int i=0;i<ns;i++)if(!strcmp(seen[i],pr))dup=true;if(!dup&&ns<64){strcpy(seen[ns++],pr);
                touch_total++;if(strlen(touch_where)<19000){char t[160];snprintf(t,sizeof t,"  %s: %s at %d,%d\n",name,pr,x,y);strcat(touch_where,t);}}}}}
}
static void check_edge(const char *name){check_touch(name);int b=edge_bad();if(b){edge_total+=b;if(strlen(edge_where)<3800){strcat(edge_where,name);strcat(edge_where," ");}}}

static void fresh_start(void){H_wipe();H_now=1000;H_left=false;HN.saved_ssid[0]=0;HN.saved_pass[0]=0;HN.result=NET_UP;HN.drop=false;HN.good_pass[0]=0;web_dead=false;bad_json=false;for(int i=0;i<3;i++)auto_dead[i]=false;http_code=200;}
static void setup_place(const char *ssid){
    // saved Wi-Fi, then type a town
    strcpy(HN.saved_ssid,ssid);strcpy(HN.saved_pass,"password123");ui_start();wait(2600);tap(K_A);wait(6000);
}

static void shots(const char *dir){
    for(int v=0;v<NVAR;v++){
        fresh_start();SC=base();VAR[v].f(&SC);H_seed(v+1);
        setup_place("HomeNet");
        // Where? -> Pick from a list -> Canada -> Toronto
        tap(K_D);tap(K_A);wait(200);tap(K_A);wait(200);tapn(K_D,9,30);tap(K_A);wait(2500);
        char nm[80];
        for(int p=0;p<5;p++){
            int hold=p==0?1800:600;wait(hold);snprintf(nm,sizeof nm,"%s_p%d",VAR[v].tag,p);dump(dir,nm);check_edge(nm);
            if(p==0){wait(1400);snprintf(nm,sizeof nm,"%s_p0b",VAR[v].tag);dump(dir,nm);check_edge(nm);}
            tap(K_R);wait(1400);
        }
    }
}

// ---------------------------------------------------------------- the setting-up screens, and things going wrong
static int kcur;
static void kb_to(const char *chars,int cols,int target){int n=strlen(chars),R=(n+cols-1)/cols;
    while(kcur/cols!=target/cols){int y=kcur/cols,x=kcur%cols;do y=(y+1)%R;while(y*cols+x>=n);kcur=y*cols+x;tap(K_D);}
    while(kcur!=target){kcur=(kcur%cols==cols-1||kcur==n-1)?kcur-kcur%cols:kcur+1;tap(K_R);}}
static void kb_type(const char *chars,int cols,const char *txt){for(const char *p=txt;*p;p++){char c=*p;if(c>='A'&&c<='Z')c+=32;const char *f=strchr(chars,c);if(!f)continue;kb_to(chars,cols,f-chars);tap(K_A);}}
static const char TOWNK[]="abcdefghijklmnopqrstuvwxyz -'.\b\n";
static const char PWK[]="abcdefghijklmnopqrstuvwxyz0123456789-_.@!#$%&*+=?\001\b\n";
static void town(const char *dir,const char *t,const char *shot){kcur=0;kb_type(TOWNK,11,t);char nm[64];snprintf(nm,sizeof nm,"%s_keys",shot);dump(dir,nm);check_edge(nm);kb_to(TOWNK,11,strlen(TOWNK)-1);tap(K_A);wait(300);snprintf(nm,sizeof nm,"%s_wait",shot);dump(dir,nm);wait(1200);snprintf(nm,sizeof nm,"%s_list",shot);dump(dir,nm);check_edge(nm);}
static void S_(const char *dir,const char *n){dump(dir,n);check_edge(n);}
static void flow(const char *dir){
    fresh_start();SC=base();H_seed(7);
    HN.nnets=4;strcpy(HN.nets[0].ssid,"HomeNet 5G");HN.nets[0].rssi=-52;strcpy(HN.nets[1].ssid,"BELL472");HN.nets[1].rssi=-70;strcpy(HN.nets[2].ssid,"Coffee Shop Free WiFi");HN.nets[2].rssi=-78;HN.nets[2].open=true;strcpy(HN.nets[3].ssid,"A very long network name for you");HN.nets[3].rssi=-88;
    strcpy(HN.good_pass,"password123");
    ui_start();wait(300);S_(dir,"f00_title_a");wait(500);S_(dir,"f01_title_b");wait(500);S_(dir,"f02_title_glint");wait(1900);S_(dir,"f03_title_press");
    tap(K_A);wait(300);S_(dir,"f04_scan");wait(1500);S_(dir,"f05_wifi");tap(K_D);tap(K_D);S_(dir,"f06_wifi_open");tap(K_D);S_(dir,"f07_wifi_long");tap(K_U);tap(K_U);tap(K_U);
    tap(K_A);wait(100);kcur=0;kb_type(PWK,13,"wrongpass");S_(dir,"f08_pw");kb_to(PWK,13,strlen(PWK)-1);tap(K_A);wait(300);S_(dir,"f09_joining");wait(1800);S_(dir,"f10_nowifi");
    tap(K_B);wait(1600);tap(K_A);wait(100);kcur=0;kb_type(PWK,13,"pass");kb_to(PWK,13,strlen(PWK)-1);tap(K_A);wait(100);S_(dir,"f11_pw_short");
    kb_to(PWK,13,strlen(PWK)-2);tap(K_A);tap(K_A);tap(K_A);tap(K_A);kcur=0;   // backspace
    wait(2300);kcur=strlen(PWK)-2;kb_type(PWK,13,"password123");kb_to(PWK,13,strlen(PWK)-1);tap(K_A);wait(2000);S_(dir,"f12_where");
    printf("saved wifi after join: %s / %s\n",HN.saved_ssid,HN.saved_pass);
    // find me: all three services down
    for(int i=0;i<3;i++)auto_dead[i]=true;tap(K_A);wait(300);S_(dir,"f13_auto");wait(3000);S_(dir,"f14_auto_fail");
    // the first two down, the third answers
    auto_dead[2]=false;tap(K_A);wait(3400);S_(dir,"f15_auto_ok");for(int i=0;i<3;i++)auto_dead[i]=false;
    tap(K_B);wait(200);S_(dir,"f15b_keys_after_findme");tap(K_B);wait(200);tap(K_U);tap(K_A);S_(dir,"f16_group");tap(K_D);tap(K_D);tap(K_D);tap(K_D);S_(dir,"f17_group_world");tap(K_A);tapn(K_U,2,30);S_(dir,"f18_spot_poles");tap(K_B);tap(K_B);
    // type a town: no such town, then the network fails mid-search, then a real one
    tap(K_D);tap(K_A);wait(100);town(dir,"Zzyzxq","f19_none");S_(dir,"f20_none_msg");
    tap(K_A);web_dead=true;kcur=0;kb_to(TOWNK,11,strlen(TOWNK)-1);tap(K_A);wait(1300);S_(dir,"f21_search_fail");web_dead=false;tap(K_B);tap(K_A);
    town(dir,"London","f22_london");tap(K_D);S_(dir,"f23_london_ca");tap(K_B);
    // back on the keyboard with London typed: rub it out
    for(int i=0;i<6;i++)tap(K_B);
    town(dir,"Llanfair","f24_long");tap(K_A);wait(2200);S_(dir,"f25_long_now");
    // the menu
    tap(K_A);S_(dir,"f26_menu");tapn(K_D,4,20);S_(dir,"f27_menu_lights");tapn(K_D,2,20);S_(dir,"f27b_menu_show");tap(K_A);
    for(int i=0;i<10;i++){char nm[32];snprintf(nm,sizeof nm,"fs%02d_show",i);S_(dir,nm);for(int j=0;j<12;j++){wait(250);snprintf(nm,sizeof nm,"fs%02d_show_%02d",i,j);S_(dir,nm);}tap(K_R);}
    S_(dir,"fs10_round");tap(K_L);S_(dir,"fs11_back_one");wait(7000);S_(dir,"fs12_auto");tap(K_B);S_(dir,"fs13_menu");tapn(K_D,4,20);S_(dir,"f28_menu_about");tap(K_A);S_(dir,"f29_about");for(int i=0;i<12;i++){tap(K_D);char nm[24];snprintf(nm,sizeof nm,"f29_about_%02d",i);S_(dir,nm);}tapn(K_U,12,20);tap(K_B);
    tapn(K_U,10,20);tap(K_A);S_(dir,"f30_places");tap(K_D);tap(K_A);S_(dir,"f31_where2");tap(K_D);tap(K_D);tap(K_A);wait(100);town(dir,"Montr","f32_montreal");tap(K_A);wait(2200);S_(dir,"f33_montreal_now");
    tap(K_A);tap(K_A);S_(dir,"f34_places2");tap(K_A);S_(dir,"f35_popt");tap(K_D);tap(K_A);S_(dir,"f36_after_remove");tap(K_B);tap(K_B);wait(1500);
    // Up/Down switches places
    tap(K_A);tap(K_A);tap(K_D);tap(K_A);tap(K_D);tap(K_D);tap(K_A);wait(100);town(dir,"Whang","f37_whang");tap(K_A);wait(2500);tap(K_U);wait(200);S_(dir,"f38_switch_toast");wait(2400);S_(dir,"f39_switched");
    // the weather service goes away: old data stays, then nothing for a new place
    web_dead=true;H_now+=16*60*1000;wait(3000);wait(45*60*1000);S_(dir,"f40_old");
    HN.drop=true;wait(1500);S_(dir,"f41_nowifi_badge");HN.drop=false;wait(25000);
    bad_json=true;web_dead=false;tap(K_A);tap(K_A);tapn(K_D,9,20);tap(K_A);wait(2000);S_(dir,"f42_badjson");bad_json=false;
    tap(K_B);wait(200);S_(dir,"f43_leave");tap(K_B);
    // a fresh start with the weather remembered from last time, and no Wi-Fi at all
    printf("gets so far: %d, last url: %.120s\n",H_gets,H_last_url);
    H_now+=1000;HN.result=NET_NONET;ui_start();wait(300);S_(dir,"f44_restart_first");wait(4000);S_(dir,"f45_restart_nonet");
    HN.result=NET_UP;wait(22000);S_(dir,"f46_restart_back");wait(1500);S_(dir,"f47_restart_now");
    // a place in the US: Fahrenheit from the first place
    fresh_start();SC=base();v_hot(&SC);strcpy(HN.saved_ssid,"HomeNet");strcpy(HN.saved_pass,"x");ui_start();wait(2600);tap(K_A);wait(6000);tap(K_D);tap(K_A);tap(K_D);tap(K_A);tapn(K_D,17,20);tap(K_A);wait(2500);S_(dir,"f48_phoenix_f");
    tap(K_R);wait(1500);S_(dir,"f50_phoenix_today");
    // the 6-place limit
    for(int i=0;i<6;i++){tap(K_A);tap(K_A);tapn(K_D,6,20);tap(K_A);tap(K_D);tap(K_A);tap(K_A);tapn(K_D,i,20);tap(K_A);wait(1500);}
    S_(dir,"f51_six");tap(K_A);tap(K_A);S_(dir,"f52_places_full");
    if(H_left)printf("left the app (expected only from the leave screen)\n");
}

// ---------------------------------------------------------------- random buttons and network trouble, for hours
static void fuzz(unsigned seed,int minutes){
    srand(seed);fresh_start();SC=base();H_seed(seed);strcpy(HN.saved_ssid,"HomeNet");strcpy(HN.saved_pass,"password123");
    HN.nnets=3;strcpy(HN.nets[0].ssid,"HomeNet");HN.nets[0].rssi=-50;strcpy(HN.nets[1].ssid,"Other");HN.nets[1].rssi=-80;strcpy(HN.nets[2].ssid,"Open");HN.nets[2].open=true;HN.nets[2].rssi=-70;
    ui_start();long steps=(long)minutes*60*30;int lefts=0;
    for(long i=0;i<steps;i++){
        if(rand()%9==0){static const uint8_t K[6]={K_U,K_D,K_L,K_R,K_A,K_B};H_keys=rand()%40==0?(K_L|K_A|K_B)&0:K[rand()%6];}else if(rand()%3==0)H_keys=0;
        if(rand()%3000==0){web_dead=!web_dead;}
        if(rand()%5000==0){HN.drop=!HN.drop;}
        if(rand()%4000==0){bad_json=!bad_json;}
        if(rand()%2000==0){http_code=rand()%4==0?503:200;}
        if(rand()%1500==0){HN.result=rand()%3==0?NET_NOPASS:NET_UP;}
        if(rand()%6000==0){const var_t *v=&VAR[rand()%NVAR];SC=base();v->f(&SC);}
        if(rand()%50000==0){H_now+=rand()%(3600*1000);}   // a long sleep
        H_now+=33;ui_frame();
        if(H_left){lefts++;H_left=false;ui_start();}
        if(edge_bad()){char nm[40];snprintf(nm,sizeof nm,"fuzz_edge_%ld",i);dump("/tmp",nm);edge_total++;if(edge_total>5)break;}
        if(i%7==0){int before=touch_total;char nm[40];snprintf(nm,sizeof nm,"fuzz%u_%ld",seed,i);check_touch(nm);if(touch_total>before&&touch_total<40)dump("/tmp/fz",nm);}
    }
    printf("fuzz seed %u: %d minutes, %d leaves, %d gets, edge problems %d, touching %d\n%s",seed,minutes,lefts,H_gets,edge_total,touch_total,touch_where);
}

// ---------------------------------------------------------------- the clip
static void clip(const char *raw,const char *snd){
    fresh_start();by_place=true;H_seed(42);strcpy(HN.saved_ssid,"HomeNet");strcpy(HN.saved_pass,"password123");HN.web_ms=700;
    // set up quietly first (not recorded): six places
    ui_start();wait(2600);tap(K_A);wait(6000);
    static const place_t P[6]={{"Toronto","Ontario","CA",43.65f,-79.38f,0},{"Miami","Florida","US",25.76f,-80.19f,0},{"Phoenix","Arizona","US",33.45f,-112.07f,0},
        {"Vancouver","British Columbia","CA",49.28f,-123.12f,0},{"London","England","GB",51.51f,-0.13f,0},{"Reykjavik","Iceland","IS",64.15f,-21.94f,0}};
    for(int i=0;i<6;i++){ui_test_add(&P[i]);wait(1200);}
    tap(K_D);wait(1500);   // round to Toronto
    // back to Toronto, then start again the way it starts every day
    H_now+=5000;
    rec=fopen(raw,"wb");H_snd=fopen(snd,"w");frames=0;uint32_t t0=H_now;fprintf(H_snd,"T0 %u\n",t0);
    ui_start();   // straight to the weather it remembered
    wait(4500);
    // Toronto: snow
    wait(2500);
    tap(K_R);wait(3000);tap(K_R);wait(3000);tap(K_R);wait(3000);tap(K_R);wait(3200);   // today, hours, 3 days, 5 days
    tap(K_R);wait(1200);                    // back to NOW
    // a tour of the sky: Up/Down switches places
    tap(K_D);wait(7500);    // Miami: a thunderstorm
    tap(K_D);wait(4500);    // Phoenix: hot sun
    tap(K_D);wait(4500);    // Vancouver: rain
    tap(K_D);wait(4200);    // London: fog
    tap(K_D);wait(4500);    // Reykjavik: a clear night
    tap(K_U);tap(K_U);tap(K_U);tap(K_U);wait(6000);   // back to Miami's storm
    tap(K_L);wait(600);tap(K_A);wait(1300);tapn(K_D,3,300);wait(900);tap(K_A);wait(1600);tap(K_A);wait(1200);tap(K_B);wait(2500);   // Settings: sound off and on
    fclose(rec);rec=NULL;fclose(H_snd);H_snd=NULL;
    printf("clip: %d frames, %.1f s\n",frames,frames/30.0);
}
// ---------------------------------------------------------------- the README pictures: the same recording as the clip, cut into parts
static void rec_to(const char *dir,const char *name){if(rec)fclose(rec);char f[256];snprintf(f,sizeof f,"%s/%s.raw",dir,name);rec=fopen(f,"wb");}
static void pics(const char *dir){
    // the very first start: the title, waiting for A
    fresh_start();by_place=true;H_seed(42);strcpy(HN.saved_ssid,"HomeNet");strcpy(HN.saved_pass,"password123");HN.web_ms=700;
    rec_to(dir,"title");ui_start();wait(3600);fclose(rec);rec=NULL;
    tap(K_A);wait(6000);
    static const place_t P[6]={{"Toronto","Ontario","CA",43.65f,-79.38f,0},{"Miami","Florida","US",25.76f,-80.19f,0},{"Phoenix","Arizona","US",33.45f,-112.07f,0},
        {"Vancouver","British Columbia","CA",49.28f,-123.12f,0},{"London","England","GB",51.51f,-0.13f,0},{"Reykjavik","Iceland","IS",64.15f,-21.94f,0}};
    for(int i=0;i<6;i++){ui_test_add(&P[i]);wait(1200);}
    tap(K_D);wait(1500);H_now+=5000;ui_start();wait(4500);   // Toronto, the way it starts every day
    rec_to(dir,"pages");wait(2500);for(int i=0;i<4;i++){tap(K_R);wait(2600);}fclose(rec);rec=NULL;tap(K_R);wait(1200);
    // the sky: one page per place
    const char *nm[5]={"miami","phoenix","vancouver","london","reykjavik"};
    for(int i=0;i<5;i++){tap(K_D);wait(1800);rec_to(dir,nm[i]);wait(i==0?7000:3000);fclose(rec);rec=NULL;}
    // the light show, from Settings
    tap(K_A);tapn(K_D,6,20);tap(K_A);wait(200);rec_to(dir,"show");wait(10*6500);fclose(rec);rec=NULL;
}
// ---------------------------------------------------------------- town names as you type
static void typeahead_w(const char *dir,const char *raw,const char *w);
static void typeahead_w(const char *dir,const char *raw,const char *w){
    fresh_start();SC=base();H_seed(7);strcpy(HN.saved_ssid,"HomeNet");strcpy(HN.saved_pass,"password123");HN.web_ms=500;toronto_guess=true;
    ui_start();wait(2600);tap(K_A);wait(3000);   // to Where?
    S_(dir,"ta00_where");
    if(raw){rec=fopen(raw,"wb");frames=0;char sn[256];snprintf(sn,sizeof sn,"%s.snd",raw);H_snd=fopen(sn,"w");fprintf(H_snd,"T0 %u\n",H_now);}
    wait(1500);tap(K_A);wait(2500);S_(dir,"ta01_findme_toronto");wait(1500);   // Find me: only as close as Toronto
    tap(K_B);wait(900);S_(dir,"ta01_keys");   // B: type my town
    kcur=0;
    for(int i=0;w[i];i++){const char *f=strchr(TOWNK,w[i]);while(kcur!=f-TOWNK){int tgt=f-TOWNK;int y=kcur/11,ty=tgt/11;if(y<ty){tap(K_D);kcur+=11;}else if(y>ty){tap(K_U);kcur-=11;}else if(kcur<tgt){tap(K_R);kcur++;}else{tap(K_L);kcur--;}wait(110);}
        wait(250);tap(K_A);char nm[32];snprintf(nm,sizeof nm,"ta%02d_typed",2+i);wait(120);S_(dir,nm);wait(i>=2?1400:500);snprintf(nm,sizeof nm,"ta%02d_ideas",2+i);S_(dir,nm);}
    for(int i=0;i<3;i++){tap(K_D);wait(220);}S_(dir,"ta07_on_ideas");wait(1200);
    tap(K_A);wait(2600);S_(dir,"ta09_added");wait(3500);
    if(raw){fclose(rec);rec=NULL;fclose(H_snd);H_snd=NULL;}
    toronto_guess=false;
}
int main(int argc,char **argv){
    const char *m=argc>1?argv[1]:"shots";
    if(!strcmp(m,"shots")){shots(argc>2?argv[2]:"/tmp");printf("edge problems: %d %s\ntouching: %d\n%s",edge_total,edge_where,touch_total,touch_where);return 0;}
    if(!strcmp(m,"clip")){clip(argv[2],argv[3]);return 0;}
    if(!strcmp(m,"pics")){pics(argv[2]);return 0;}
    if(!strcmp(m,"typeahead")){typeahead_w(argv[2],argc>3?argv[3]:NULL,argc>4?argv[4]:"pene");printf("edge problems: %d %s\ntouching: %d\n%s",edge_total,edge_where,touch_total,touch_where);return 0;}
    if(!strcmp(m,"fuzz")){fuzz(argc>2?atoi(argv[2]):1,argc>3?atoi(argv[3]):60);return 0;}
    if(!strcmp(m,"flow")){flow(argc>2?argv[2]:"/tmp");printf("edge problems: %d %s\ntouching: %d\n%s",edge_total,edge_where,touch_total,touch_where);return 0;}
    return 0;
}
