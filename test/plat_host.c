// NIMBUS tests: a pretend POOM on a computer. Frames, lights and sounds are written to a file for checking and clips.
#include "plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"
uint32_t H_now;uint8_t H_keys;uint8_t H_fb[1024];uint8_t H_led[9][3];int H_contrast=255;bool H_left;
FILE *H_snd;
uint32_t p_ms(void){return H_now;}
int64_t H_utc0;uint32_t H_utc_ms;   // the web's clock, as its answers would give it (0: no clock yet)
int64_t p_utc(void){if(!H_utc0)return 0;return H_utc0+(int64_t)(H_now-H_utc_ms)/1000;}
uint8_t p_keys(void){return H_keys;}
void p_show(const uint8_t fb[1024]){memcpy(H_fb,fb,1024);}
void p_contrast(uint8_t c){H_contrast=c;}
void p_leds(const uint8_t rgb[9][3]){memcpy(H_led,rgb,27);}
void p_tone(int hz,int ms){if(H_snd)fprintf(H_snd,"%u %d %d\n",H_now,hz,ms);}
static uint32_t rs=12345;uint32_t p_rand(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
void H_seed(uint32_t s){rs=s?s:1;}
// storage
static struct{char k[16];uint8_t d[4096];size_t n;}kv[8];static int nkv;
bool p_load(const char *key,void *d,size_t n){for(int i=0;i<nkv;i++)if(!strcmp(kv[i].k,key)){if(kv[i].n!=n)return false;memcpy(d,kv[i].d,n);return true;}return false;}
void p_save(const char *key,const void *d,size_t n){int i;for(i=0;i<nkv;i++)if(!strcmp(kv[i].k,key))break;if(i==nkv){if(nkv>=8)return;nkv++;}snprintf(kv[i].k,16,"%s",key);if(n>4096)n=4096;memcpy(kv[i].d,d,n);kv[i].n=n;}
void H_wipe(void){nkv=0;}
void p_leave(void){H_left=true;}
// Wi-Fi
H_net_t HN={.join_ms=1800,.result=NET_UP,.web_ms=900};
static int ns=NET_IDLE;static uint32_t join_end;static char want[33];
void p_join(const char *ssid,const char *pass){snprintf(want,33,"%s",ssid);ns=NET_JOINING;join_end=H_now+HN.join_ms;
    if(HN.good_pass[0]&&strcmp(pass,HN.good_pass))HN.pending=NET_NOPASS;else HN.pending=HN.result;}
int p_net(void){if(ns==NET_JOINING&&H_now>=join_end)ns=HN.pending;if(ns==NET_UP&&HN.drop)ns=NET_FAILED;return ns;}
int p_rssi(void){return ns==NET_UP?-58:0;}
static uint32_t scan_end;void p_scan(void){scan_end=H_now+1500;if(ns==NET_UP)ns=NET_IDLE;}
int p_scan_done(ap_t *o,int max){if(H_now<scan_end)return -1;int n=HN.nnets<max?HN.nnets:max;for(int i=0;i<n;i++)o[i]=HN.nets[i];return n;}
bool p_shared_wifi(char s[33],char p[65]){if(!HN.saved_ssid[0])return false;strcpy(s,HN.saved_ssid);strcpy(p,HN.saved_pass);return true;}
void p_shared_wifi_set(const char *s,const char *p){snprintf(HN.saved_ssid,33,"%s",s);snprintf(HN.saved_pass,65,"%s",p);}
// web
static int ws=WEB_IDLE;static uint32_t web_end;static char *body;static int wcode;char H_last_url[1024];int H_gets;
void p_get(const char *url){snprintf(H_last_url,1024,"%s",url);H_gets++;ws=WEB_BUSY;web_end=H_now+HN.web_ms;free(body);body=NULL;wcode=0;
    body=H_answer(url,&wcode);}
int p_got(const char **b,int *code){if(ws==WEB_BUSY&&H_now>=web_end)ws=body?WEB_OK:WEB_FAIL;if(ws==WEB_OK||ws==WEB_FAIL){*b=body?body:"";*code=wcode;int r=ws;ws=WEB_IDLE;return r;}return ws;}
