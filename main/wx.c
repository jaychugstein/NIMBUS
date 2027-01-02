// NIMBUS: the weather service's answers, turned into what the screens need.
#include "wx.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <strings.h>

int wx_kind(int c){
    switch(c){
    case 0: return K_CLEAR; case 1: return K_MOSTLY; case 2: return K_PARTLY; case 3: return K_CLOUDY;
    case 45: case 48: return K_FOG;
    case 51: case 53: case 55: return K_DRIZZLE;
    case 56: case 57: return K_FZDRIZZLE;
    case 61: case 63: case 80: case 81: return K_RAIN;
    case 65: case 82: return K_HEAVYRAIN;
    case 66: case 67: return K_FZRAIN;
    case 71: case 73: case 77: case 85: return K_SNOW;
    case 75: case 86: return K_HEAVYSNOW;
    case 95: case 97: return K_THUNDER;
    case 96: case 99: return K_HAIL;
    }
    if(c<0) return K_CLOUDY;
    if(c<45) return K_CLOUDY; if(c<50) return K_FOG; if(c<60) return K_DRIZZLE; if(c<70) return K_RAIN; if(c<80) return K_SNOW; if(c<90) return K_RAIN; return K_THUNDER;
}
const char *wx_word(int c,bool day){
    switch(c){
    case 0: return day?"SUNNY":"CLEAR"; case 1: return day?"MOSTLY SUNNY":"MOSTLY CLEAR"; case 2: return "PARTLY CLOUDY"; case 3: return "CLOUDY";
    case 45: return "FOG"; case 48: return "FREEZING FOG";
    case 51: return "LIGHT DRIZZLE"; case 53: return "DRIZZLE"; case 55: return "HEAVY DRIZZLE";
    case 56: case 57: return "FREEZING DRIZZLE";
    case 61: return "LIGHT RAIN"; case 63: return "RAIN"; case 65: return "HEAVY RAIN";
    case 66: case 67: return "FREEZING RAIN";
    case 71: return "LIGHT SNOW"; case 73: return "SNOW"; case 75: return "HEAVY SNOW"; case 77: return "SNOW GRAINS";
    case 80: return "SHOWERS"; case 81: return "RAIN SHOWERS"; case 82: return "DOWNPOURS";
    case 85: return "SNOW SHOWERS"; case 86: return "SNOW SQUALLS";
    case 95: return "THUNDERSTORM"; case 97: return "BIG THUNDERSTORM"; case 96: case 99: return "STORM + HAIL";
    }
    static const char *K[K_N]={"SUNNY","MOSTLY SUNNY","PARTLY CLOUDY","CLOUDY","FOG","DRIZZLE","FREEZING DRIZZLE","RAIN","HEAVY RAIN","FREEZING RAIN","SNOW","HEAVY SNOW","THUNDERSTORM","STORM + HAIL"};
    return K[wx_kind(c)];
}
const char *wx_short(int c){
    static const char *K[K_N]={"SUN","SUNNY","PARTLY","CLOUDY","FOG","DRIZZLE","ICY","RAIN","POURING","ICY","SNOW","BLIZZARD","STORMS","HAIL"};
    return K[wx_kind(c)];
}
bool wx_wet(int k){return k>=K_DRIZZLE;}
bool wx_cold_kind(int k){return k==K_FZDRIZZLE||k==K_FZRAIN||k==K_SNOW||k==K_HEAVYSNOW;}

// ---------------------------------------------------------------- names: the screen font has plain letters only
// turns "Montréal" into "Montreal" and "Whangārei" into "Whangarei"; anything it can't spell is left out
static void fold(char *out,int max,const char *in){
    int n=0;const unsigned char *s=(const unsigned char*)in;
    while(*s&&n<max-1){
        unsigned cp;int len;
        if(*s<0x80){cp=*s;len=1;}else if((*s&0xE0)==0xC0&&s[1]){cp=((s[0]&31)<<6)|(s[1]&63);len=2;}
        else if((*s&0xF0)==0xE0&&s[1]&&s[2]){cp=((s[0]&15)<<12)|((s[1]&63)<<6)|(s[2]&63);len=3;}
        else if((*s&0xF8)==0xF0&&s[1]&&s[2]&&s[3]){cp=0x10000;len=4;}else{s++;continue;}
        s+=len;const char *r=NULL;char one[2]={0,0};
        if(cp<0x80){if(cp>=32&&cp<127&&cp!='`'){one[0]=cp;r=one;}}
        else if(cp>=0xC0&&cp<=0x17F){   // accented letters (Latin-1 and Latin Extended-A) to their plain letter
            static const char L[]="AAAAAA?CEEEEIIIIDNOOOOO?OUUUUYT?aaaaaa?ceeeeiiiidnooooo?ouuuuytyAaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIi??JjKkkLlLlLlLlLlNnNnNnnNnOoOoOo??RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
            if(cp==0xC6)r="AE";else if(cp==0xE6)r="ae";else if(cp==0xDF)r="ss";else if(cp==0x152)r="OE";else if(cp==0x153)r="oe";else if(cp==0x132)r="IJ";else if(cp==0x133)r="ij";
            else if(L[cp-0xC0]!='?'){one[0]=L[cp-0xC0];r=one;}
        }
        else if(cp==0x2019||cp==0x2018)r="'";else if(cp==0x2013||cp==0x2014)r="-";
        if(r)for(;*r&&n<max-1;r++)out[n++]=*r;
    }
    out[n]=0;
    while(n>0&&out[n-1]==' ')out[--n]=0;
}
static const char *js(cJSON *o,const char *k){cJSON *x=cJSON_GetObjectItem(o,k);return cJSON_IsString(x)?x->valuestring:NULL;}
static bool jnum(cJSON *o,const char *k,double *v){cJSON *x=cJSON_GetObjectItem(o,k);if(!cJSON_IsNumber(x))return false;*v=x->valuedouble;return isfinite(*v);}
static bool ok_ll(double la,double lo){return la>=-90&&la<=90&&lo>=-180&&lo<=180&&!(la==0&&lo==0);}

// ---------------------------------------------------------------- addresses
void wx_url_forecast(char *o,const place_t *p){
    snprintf(o,WX_URL_MAX,"https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
        "&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m,precipitation"
        "&hourly=temperature_2m,weather_code,precipitation_probability,is_day"
        "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset,uv_index_max,wind_speed_10m_max"
        "&minutely_15=precipitation,snowfall&forecast_minutely_15=%d"
        "&timezone=auto&forecast_days=%d&forecast_hours=25",p->lat,p->lon,WX_Q+1,WX_D);
}
void wx_url_air(char *o,const place_t *p){
    snprintf(o,WX_URL_MAX,"https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.3f&longitude=%.3f"
        "&current=us_aqi&hourly=pm2_5,ozone,nitrogen_dioxide&past_hours=3&forecast_hours=1&timezone=auto",p->lat,p->lon);
}
static bool cc_is(const char *cc,const char *const *list,int n){for(int i=0;i<n;i++)if(!strcmp(cc,list[i]))return true;return false;}
static const char *const US_CC[]={"US","PR","GU","VI","AS","MP"};
bool wx_alerts_here(const char *cc){return !strcmp(cc,"CA")||cc_is(cc,US_CC,6);}
void wx_url_alerts(char *o,const place_t *p){
    if(!strcmp(p->cc,"CA"))   // Environment Canada: the warnings whose areas cover this spot, without the map shapes
        snprintf(o,WX_URL_MAX,"https://api.weather.gc.ca/collections/weather-alerts/items?f=json&lang=en&skipGeometry=true&limit=20"
            "&bbox=%.3f,%.3f,%.3f,%.3f&properties=alert_name_en,alert_type,risk_colour_en,alert_text_en,expiration_datetime,status_en",p->lon-0.005f,p->lat-0.005f,p->lon+0.005f,p->lat+0.005f);
    else snprintf(o,WX_URL_MAX,"https://api.weather.gov/alerts/active?point=%.4f,%.4f",p->lat,p->lon);
}
void wx_url_search(char *o,const char *typed){
    char q[96];int n=0;
    for(const unsigned char *s=(const unsigned char*)typed;*s&&n<90;s++){
        if(isalnum(*s)||*s=='-'||*s=='.')q[n++]=*s;
        else if(*s==' '){q[n++]='%';q[n++]='2';q[n++]='0';}
        else{static const char H[]="0123456789ABCDEF";q[n++]='%';q[n++]=H[*s>>4];q[n++]=H[*s&15];}
    }
    q[n]=0;
    snprintf(o,WX_URL_MAX,"https://geocoding-api.open-meteo.com/v1/search?name=%s&count=10&language=en&format=json",q);
}
const char *WX_AUTO_URL[3]={"https://ipapi.co/json/","https://ipwho.is/","http://ip-api.com/json/?fields=status,city,regionName,countryCode,lat,lon"};

// ---------------------------------------------------------------- time
int wx_dow(int y,int m,int d){static const int t[12]={0,3,2,5,0,3,5,1,4,6,2,4};if(m<3)y--;return (y+y/4-y/100+y/400+t[(m-1)%12]+d)%7;}
const char *WX_DAY3[7]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
const char *WX_DAYLONG[7]={"SUNDAY","MONDAY","TUESDAY","WEDNESDAY","THURSDAY","FRIDAY","SATURDAY"};
// "2026-12-30T08:15" or "2026-12-30"
static bool ptime(const char *s,int *y,int *mo,int *d,int *h,int *mi){
    if(!s)return false;int a=0,b=0,c=0,e=0,f=0;
    int n=sscanf(s,"%d-%d-%dT%d:%d",&a,&b,&c,&e,&f);
    if(n<3||a<1900||a>3000||b<1||b>12||c<1||c>31)return false;
    if(n<5){e=0;f=0;}if(e<0||e>23||f<0||f>59)return false;
    *y=a;*mo=b;*d=c;if(h)*h=e;if(mi)*mi=f;return true;
}

// ---------------------------------------------------------------- the forecast
bool wx_parse_forecast(const char *json,wx_t *w){
    memset(w,0,sizeof *w);
    cJSON *r=cJSON_Parse(json);if(!r)return false;
    bool ok=false;double v;
    cJSON *cur=cJSON_GetObjectItem(r,"current"),*hr=cJSON_GetObjectItem(r,"hourly"),*dy=cJSON_GetObjectItem(r,"daily");
    if(!cJSON_IsObject(cur)||!cJSON_IsObject(dy))goto done;
    if(jnum(r,"utc_offset_seconds",&v))w->utc_off=(int)v;
    if(!ptime(js(cur,"time"),&w->y,&w->mo,&w->d,&w->h,&w->mi))goto done;
    w->dow=wx_dow(w->y,w->mo,w->d);
    if(!jnum(cur,"temperature_2m",&v))goto done; w->temp=v;
    w->feels=jnum(cur,"apparent_temperature",&v)?v:w->temp;
    w->hum=jnum(cur,"relative_humidity_2m",&v)?(int)v:-1;
    w->is_day=jnum(cur,"is_day",&v)?(v!=0):(w->h>=7&&w->h<19);
    w->code=jnum(cur,"weather_code",&v)?(int)v:3;
    w->wind=jnum(cur,"wind_speed_10m",&v)?v:0; w->gust=jnum(cur,"wind_gusts_10m",&v)?v:w->wind;
    w->wdir=jnum(cur,"wind_direction_10m",&v)?(int)v:-1; w->precip=jnum(cur,"precipitation",&v)?v:0;
    // days
    {   cJSON *t=cJSON_GetObjectItem(dy,"time"),*c=cJSON_GetObjectItem(dy,"weather_code"),*mx=cJSON_GetObjectItem(dy,"temperature_2m_max"),*mn=cJSON_GetObjectItem(dy,"temperature_2m_min"),
              *pp=cJSON_GetObjectItem(dy,"precipitation_probability_max"),*sr=cJSON_GetObjectItem(dy,"sunrise"),*ss=cJSON_GetObjectItem(dy,"sunset"),
              *uv=cJSON_GetObjectItem(dy,"uv_index_max"),*wm=cJSON_GetObjectItem(dy,"wind_speed_10m_max");
        int n=cJSON_GetArraySize(t);int k=0;
        for(int i=0;i<n&&k<WX_D;i++){int y,mo,d;cJSON *e;
            if(!ptime(cJSON_GetArrayItem(t,i)?cJSON_GetArrayItem(t,i)->valuestring:NULL,&y,&mo,&d,NULL,NULL))continue;
            if(y*400+mo*32+d<w->y*400+w->mo*32+w->d)continue;   // a day already gone
            e=cJSON_GetArrayItem(mx,i);if(!cJSON_IsNumber(e))continue;w->dmax[k]=e->valuedouble;
            e=cJSON_GetArrayItem(mn,i);if(!cJSON_IsNumber(e))continue;w->dmin[k]=e->valuedouble;
            e=cJSON_GetArrayItem(c,i);w->dcode[k]=cJSON_IsNumber(e)?e->valueint:3;
            e=cJSON_GetArrayItem(pp,i);w->dpop[k]=cJSON_IsNumber(e)?(int)e->valuedouble:-1;
            e=cJSON_GetArrayItem(uv,i);w->uv[k]=cJSON_IsNumber(e)?e->valuedouble:-1;
            e=cJSON_GetArrayItem(wm,i);w->dwind[k]=cJSON_IsNumber(e)?e->valuedouble:-1;
            int a,b,cc,h,mi;
            e=cJSON_GetArrayItem(sr,i);w->rise[k]=cJSON_IsString(e)&&ptime(e->valuestring,&a,&b,&cc,&h,&mi)&&a==y&&b==mo&&cc==d?h*60+mi:-1;
            e=cJSON_GetArrayItem(ss,i);w->set[k]=cJSON_IsString(e)&&ptime(e->valuestring,&a,&b,&cc,&h,&mi)&&a==y&&b==mo&&cc==d?h*60+mi:-1;
            if(w->rise[k]>=0&&w->rise[k]==w->set[k])w->rise[k]=w->set[k]=-1;   // the sun doesn't rise or set that day (far north or south)
            w->dmo[k]=mo;w->dd[k]=d;w->ddow[k]=wx_dow(y,mo,d);k++;
        }
        w->nd=k;if(k<1)goto done;
    }
    // hours, from this hour on
    if(cJSON_IsObject(hr)){
        cJSON *t=cJSON_GetObjectItem(hr,"time"),*tt=cJSON_GetObjectItem(hr,"temperature_2m"),*c=cJSON_GetObjectItem(hr,"weather_code"),*pp=cJSON_GetObjectItem(hr,"precipitation_probability"),*dd=cJSON_GetObjectItem(hr,"is_day");
        int n=cJSON_GetArraySize(t),k=0;long now=((long)(w->y*13+w->mo)*32+w->d)*24+w->h;
        for(int i=0;i<n&&k<WX_H;i++){int y,mo,d,h,mi;cJSON *e=cJSON_GetArrayItem(t,i);
            if(!cJSON_IsString(e)||!ptime(e->valuestring,&y,&mo,&d,&h,&mi))continue;
            long at=((long)(y*13+mo)*32+d)*24+h;if(at<now)continue;
            e=cJSON_GetArrayItem(tt,i);if(!cJSON_IsNumber(e))continue;
            if(k==0)w->h0=h;
            w->htemp[k]=e->valuedouble;e=cJSON_GetArrayItem(c,i);w->hcode[k]=cJSON_IsNumber(e)?e->valueint:3;
            e=cJSON_GetArrayItem(pp,i);w->hpop[k]=cJSON_IsNumber(e)?(int)e->valuedouble:-1;
            e=cJSON_GetArrayItem(dd,i);w->hday[k]=cJSON_IsNumber(e)?(e->valuedouble!=0):(h>=7&&h<19);k++;
        }
        w->nh=k;
    }
    // the next 2 hours in 15 minute steps, from the step we're in now
    {   cJSON *q=cJSON_GetObjectItem(r,"minutely_15");
        if(cJSON_IsObject(q)){cJSON *t=cJSON_GetObjectItem(q,"time"),*pr=cJSON_GetObjectItem(q,"precipitation"),*sn=cJSON_GetObjectItem(q,"snowfall");
            int n=cJSON_GetArraySize(t),k=0;long nowq=(((long)(w->y*13+w->mo)*32+w->d)*24+w->h)*60+w->mi/15*15;
            for(int i=0;i<n&&k<WX_Q;i++){int y,mo,d,h,mi;cJSON *e=cJSON_GetArrayItem(t,i);
                if(!cJSON_IsString(e)||!ptime(e->valuestring,&y,&mo,&d,&h,&mi))continue;
                long at=(((long)(y*13+mo)*32+d)*24+h)*60+mi;if(at<nowq)continue;
                e=cJSON_GetArrayItem(pr,i);if(!cJSON_IsNumber(e))continue;
                if(k==0)w->q0=h*60+mi;else if((h*60+mi-w->q0-15*k+2880)%1440)break;   // steps must follow on, 15 minutes apart
                w->qmm[k]=e->valuedouble<0?0:e->valuedouble;e=cJSON_GetArrayItem(sn,i);w->qsnow[k]=cJSON_IsNumber(e)&&e->valuedouble>0?e->valuedouble:0;k++;}
            w->nq=k;}
    }
    ok=true;w->ok=true;
done:
    cJSON_Delete(r);
    if(!ok)memset(w,0,sizeof *w);
    return ok;
}

// ---------------------------------------------------------------- typed town search
int wx_parse_search(const char *json,place_t *out,int max){
    cJSON *r=cJSON_Parse(json);if(!r)return -1;
    cJSON *a=cJSON_GetObjectItem(r,"results");int n=0;
    if(cJSON_IsArray(a)){int m=cJSON_GetArraySize(a);
        for(int i=0;i<m&&n<max;i++){cJSON *e=cJSON_GetArrayItem(a,i);double la,lo;
            if(!jnum(e,"latitude",&la)||!jnum(e,"longitude",&lo)||!ok_ll(la,lo)||!js(e,"name"))continue;
            place_t *p=&out[n];memset(p,0,sizeof *p);fold(p->name,sizeof p->name,js(e,"name"));if(!p->name[0])continue;
            const char *a1=js(e,"admin1");if(!a1)a1=js(e,"country");if(a1)fold(p->region,sizeof p->region,a1);
            const char *cc=js(e,"country_code");if(cc&&strlen(cc)==2){p->cc[0]=toupper((unsigned char)cc[0]);p->cc[1]=toupper((unsigned char)cc[1]);}
            p->lat=la;p->lon=lo;
            bool dup=false;for(int k=0;k<n;k++)if(!strcmp(out[k].name,p->name)&&!strcmp(out[k].region,p->region)&&!strcmp(out[k].cc,p->cc))dup=true;
            if(!dup)n++;
        }
    }
    cJSON_Delete(r);return n;
}

// ---------------------------------------------------------------- AUTO
bool wx_parse_auto(int which,const char *json,place_t *p){
    cJSON *r=cJSON_Parse(json);if(!r)return false;bool ok=false;double la,lo;
    memset(p,0,sizeof *p);
    const char *city=NULL,*reg=NULL,*cc=NULL;
    if(which==0){cJSON *er=cJSON_GetObjectItem(r,"error");if(cJSON_IsTrue(er))goto done;
        city=js(r,"city");reg=js(r,"region");cc=js(r,"country_code");if(!jnum(r,"latitude",&la)||!jnum(r,"longitude",&lo))goto done;}
    else if(which==1){if(!cJSON_IsTrue(cJSON_GetObjectItem(r,"success")))goto done;
        city=js(r,"city");reg=js(r,"region");cc=js(r,"country_code");if(!jnum(r,"latitude",&la)||!jnum(r,"longitude",&lo))goto done;}
    else{const char *st=js(r,"status");if(!st||strcmp(st,"success"))goto done;
        city=js(r,"city");reg=js(r,"regionName");cc=js(r,"countryCode");if(!jnum(r,"lat",&la)||!jnum(r,"lon",&lo))goto done;}
    if(!ok_ll(la,lo))goto done;
    fold(p->name,sizeof p->name,city&&*city?city:"Near you");if(!p->name[0])strcpy(p->name,"Near you");
    if(reg)fold(p->region,sizeof p->region,reg);
    if(cc&&strlen(cc)==2){p->cc[0]=toupper((unsigned char)cc[0]);p->cc[1]=toupper((unsigned char)cc[1]);}
    p->lat=la;p->lon=lo;p->autoloc=1;ok=true;
done:
    cJSON_Delete(r);return ok;
}

// ---------------------------------------------------------------- units
float wx_t_show(float c,bool f){return f?c*9.f/5.f+32.f:c;}
float wx_w_show(float k,bool f){return f?k*0.621371f:k;}
int wx_round(float v){return (int)floorf(v+0.5f);}
const char *wx_compass(int d){static const char *C[8]={"N","NE","E","SE","S","SW","W","NW"};if(d<0)return "";return C[((d%360+360)%360+22)/45%8];}
bool wx_fahrenheit_country(const char *cc){static const char *F[]={"US","PR","GU","VI","AS","MP","BS","KY","LR","PW","FM","MH","BZ"};for(unsigned i=0;i<sizeof F/sizeof*F;i++)if(!strcmp(cc,F[i]))return true;return false;}
float wx_today_high(const wx_t *w){float h=w->nd?w->dmax[0]:w->temp;return w->temp>h?w->temp:h;}
float wx_tonight_low(const wx_t *w){
    if(w->nh<2)return w->nd>1?w->dmin[1]:w->dmin[0];
    // tonight is 6 pm to 8 am; in the evening and the small hours it starts now
    int h=w->h0,from=(h>=5&&h<18)?18-h:0,until=h<5?8-h:(24-h)+8;if(until>w->nh)until=w->nh;
    if(from>=until)return w->nd>1?w->dmin[1]:w->dmin[0];
    float lo=1e9f;for(int i=from;i<until;i++)if(w->htemp[i]<lo)lo=w->htemp[i];
    if(from==0&&w->temp<lo)lo=w->temp;return lo;
}

// ---------------------------------------------------------------- rain or snow in the next hour
static bool q_wet(const wx_t *w,int i){return w->qmm[i]>=0.1f||w->qsnow[i]>=0.1f;}
static bool q_snow(const wx_t *w,int i){return w->qsnow[i]>0&&w->qsnow[i]*7.f>=w->qmm[i];}   // 1 cm of snow is about 0.7 mm of water, or more
const char *wx_soon(const wx_t *w,int lm,char *o){
    if(w->nq<2)return NULL;
    int rel[WX_Q],c=-1;for(int i=0;i<w->nq;i++){int d=((w->q0+15*i-lm)%1440+1440)%1440;if(d>720)d-=1440;rel[i]=d;if(d<=0&&d>-15)c=i;}
    if(c<0)return NULL;   // the steps are all in the past (an old forecast) or all still to come
    if(!q_wet(w,c)){for(int j=c+1;j<w->nq&&rel[j]<=60;j++)if(q_wet(w,j)){const char *what=q_snow(w,j)?"Snow":"Rain";int m=rel[j];
            if(m<5)snprintf(o,32,"%s soon",what);else snprintf(o,32,"%s in %d min",what,(m+2)/5*5);return o;}
        return NULL;}
    for(int j=c+1;j<w->nq&&rel[j]<=60;j++)if(!q_wet(w,j)&&(j+1>=w->nq||!q_wet(w,j+1))){const char *what=q_snow(w,c)?"Snow":"Rain";int m=rel[j];
        (void)what;if(m<5)snprintf(o,32,"Dry soon");else snprintf(o,32,"Dry in %d min",(m+2)/5*5);return o;}
    return NULL;
}

// ---------------------------------------------------------------- air quality
static bool avg_last(cJSON *a,int n,double *v){int m=cJSON_GetArraySize(a),k=0;double s=0;for(int i=m-1;i>=0&&k<n;i--){cJSON *e=cJSON_GetArrayItem(a,i);if(cJSON_IsNumber(e)&&isfinite(e->valuedouble)&&e->valuedouble>=0){s+=e->valuedouble;k++;}}if(k<2)return false;*v=s/k;return true;}
bool wx_parse_air(const char *json,aq_t *a){
    memset(a,0,sizeof *a);a->us=-1;a->aqhi=-1;
    cJSON *r=cJSON_Parse(json);if(!r)return false;double v;
    cJSON *cur=cJSON_GetObjectItem(r,"current"),*hr=cJSON_GetObjectItem(r,"hourly");
    if(cJSON_IsObject(cur)&&jnum(cur,"us_aqi",&v)&&v>=0)a->us=(int)(v+0.5);
    if(cJSON_IsObject(hr)){double pm,o3,no2;
        // Canada's Air Quality Health Index, from 3 hour averages: ozone and nitrogen dioxide in ppb (from micrograms at 25 C), fine particles in micrograms
        if(avg_last(cJSON_GetObjectItem(hr,"pm2_5"),3,&pm)&&avg_last(cJSON_GetObjectItem(hr,"ozone"),3,&o3)&&avg_last(cJSON_GetObjectItem(hr,"nitrogen_dioxide"),3,&no2)){
            double x=(exp(0.000871*(no2/1.88))-1)+(exp(0.000537*(o3/1.96))-1)+(exp(0.000487*pm)-1);a->aqhi=(float)(10.0/10.4*100.0*x);}}
    a->ok=a->us>=0||a->aqhi>=0;cJSON_Delete(r);return a->ok;
}
int wx_air_level(const aq_t *a,const char *cc,const char **word){   // Canada's AQHI shows as 1 to 10, then 10+ (returned as 11)
    *word="";if(!a||!a->ok)return -1;
    if(!strcmp(cc,"CA")&&a->aqhi>=0){int n=(int)floorf(a->aqhi+0.5f);if(n<1)n=1;if(n>10)n=11;*word=n<=3?"LOW":n<=6?"MOD":n<=10?"HIGH":"V.HIGH";return n;}
    if(a->us<0)return -1;int u=a->us;*word=u<=50?"GOOD":u<=100?"MOD":u<=150?"POOR":u<=200?"BAD":u<=300?"V.BAD":"HAZARD";return u;
}

// ---------------------------------------------------------------- weather warnings
static long days_civil(int y,int m,int d){y-=m<=2;long era=(y>=0?y:y-399)/400;int yoe=y-era*400;int doy=(153*(m+(m>2?-3:9))+2)/5+d-1;int doe=yoe*365+yoe/4-yoe/100+doy;return era*146097+doe-730425;}   // days since 2000-01-01
int32_t wx_utc_now(const wx_t *w,int later){return (int32_t)(days_civil(w->y,w->mo,w->d)*1440+w->h*60+w->mi-w->utc_off/60+later);}
// "2027-01-02T17:00:00Z", "2027-01-02T12:00:00-05:00" -> minutes since 2000 (UTC); 0 if it can't be read
static int32_t iso_utc(const char *s){
    if(!s)return 0;int y,mo,d,h,mi;if(!ptime(s,&y,&mo,&d,&h,&mi))return 0;
    int32_t t=(int32_t)(days_civil(y,mo,d)*1440+h*60+mi);
    const char *z=strchr(s,'T');if(!z)return t;z++;while(*z&&*z!='Z'&&*z!='+'&&*z!='-')z++;
    if(*z=='+'||*z=='-'){int oh=0,om=0;if(sscanf(z+1,"%d:%d",&oh,&om)>=1){int off=oh*60+om;t+=*z=='+'?-off:off;}}
    return t;
}
static void tidy(char *out,int max,const char *in){   // plain letters, one space between words, cut with ... if too long (only the start is read: what's kept is shorter)
    static char raw[1200],tmp[1200];snprintf(raw,sizeof raw,"%s",in?in:"");for(char *c=raw;*c;c++)if(*c=='\n'||*c=='\r'||*c=='\t')*c=' ';
    for(char *c=strstr(raw,"###");c;c=strstr(c,"###"))memset(c,' ',3);   // the weather office's end-of-message marks
    fold(tmp,sizeof tmp,raw);int n=0;bool sp=false;
    for(const char *s=tmp;*s;s++){char c=*s;if(c=='\n'||c=='\r'||c=='\t')c=' ';if(c==' '){if(n&&!sp)sp=true;continue;}
        if(sp){if(n<max-1)out[n++]=' ';sp=false;}if(n>=max-1)break;out[n++]=c;}
    out[n]=0;if((int)strlen(tmp)>n+1&&n>=max-1){int k=max-4;while(k>0&&out[k]!=' ')k--;if(k<max/2)k=max-4;strcpy(out+k,"...");}
}
static int sev(char c){return c=='r'?3:c=='o'?2:c=='y'?1:0;}
static bool has_ci(const char *s,const char *w){if(!s)return false;int n=strlen(w);for(;*s;s++)if(!strncasecmp(s,w,n))return true;return false;}
// an answer cut short (the POOM keeps the first 32 KB): keep the warnings that arrived whole
static cJSON *salvage(const char *json){
    const char *f=strstr(json,"\"features\"");if(!f)return NULL;f=strchr(f,'[');if(!f)return NULL;
    int depth=0;bool str=false,esc=false;const char *last=NULL;
    for(const char *c=f+1;*c;c++){
        if(str){if(esc)esc=false;else if(*c=='\\')esc=true;else if(*c=='"')str=false;continue;}
        if(*c=='"')str=true;else if(*c=='{'||*c=='[')depth++;else if(*c=='}'||*c==']'){if(depth==0)break;if(--depth==0)last=c+1;}}
    if(!last)return NULL;
    size_t n=last-(f+1);char *b=malloc(n+20);if(!b)return NULL;
    memcpy(b,"{\"features\":[",13);memcpy(b+13,f+1,n);memcpy(b+13+n,"]}",3);
    cJSON *r=cJSON_Parse(b);free(b);return r;
}
bool wx_parse_alerts(const char *json,const char *cc,int32_t now,alerts_t *o){
    memset(o,0,sizeof *o);
    cJSON *r=cJSON_Parse(json);if(!r)r=salvage(json);if(!r)return false;
    cJSON *f=cJSON_GetObjectItem(r,"features");if(!cJSON_IsArray(f)){cJSON_Delete(r);return false;}
    bool ca=!strcmp(cc,"CA");int m=cJSON_GetArraySize(f);
    for(int i=0;i<m;i++){cJSON *p=cJSON_GetObjectItem(cJSON_GetArrayItem(f,i),"properties");if(!cJSON_IsObject(p))continue;
        const char *name,*col,*text,*until;char c='g';
        if(ca){name=js(p,"alert_name_en");col=js(p,"risk_colour_en");text=js(p,"alert_text_en");until=js(p,"expiration_datetime");
            const char *st=js(p,"status_en");if(has_ci(st,"ended")||has_ci(st,"cancel"))continue;
            if(col){if(has_ci(col,"red"))c='r';else if(has_ci(col,"orange"))c='o';else if(has_ci(col,"yellow"))c='y';}}
        else{name=js(p,"event");col=js(p,"severity");text=js(p,"description");until=js(p,"ends");if(!until)until=js(p,"expires");
            const char *st=js(p,"status"),*mt=js(p,"messageType");if((st&&strcmp(st,"Actual"))||(mt&&!strcmp(mt,"Cancel")))continue;
            if(col){if(!strcmp(col,"Extreme"))c='r';else if(!strcmp(col,"Severe"))c='o';else if(!strcmp(col,"Moderate"))c='y';}}
        if(!name||!*name)continue;
        int32_t u=iso_utc(until);if(u&&now&&u<=now)continue;   // already over
        char nm[40];tidy(nm,sizeof nm,name);if(!nm[0])continue;nm[0]=toupper((unsigned char)nm[0]);
        int k=-1;for(int j=0;j<o->n;j++)if(!strcasecmp(o->a[j].name,nm))k=j;   // the same warning for the next area over
        if(k>=0){if(u>o->a[k].until)o->a[k].until=u;if(sev(c)>sev(o->a[k].colour))o->a[k].colour=c;continue;}
        alert_t a;memset(&a,0,sizeof a);snprintf(a.name,sizeof a.name,"%s",nm);a.colour=c;a.until=u;tidy(a.text,sizeof a.text,text);
        if(o->n<WX_NAL)o->a[o->n++]=a;
        else{int lo=0;for(int j=1;j<o->n;j++)if(sev(o->a[j].colour)<sev(o->a[lo].colour))lo=j;if(sev(c)>sev(o->a[lo].colour))o->a[lo]=a;}
    }
    // the most serious first
    for(int x=0;x<o->n;x++)for(int y=x+1;y<o->n;y++)if(sev(o->a[y].colour)>sev(o->a[x].colour)){alert_t t=o->a[x];o->a[x]=o->a[y];o->a[y]=t;}
    o->ok=true;cJSON_Delete(r);return true;
}
