// NIMBUS: the POOM side of things. Screen, buttons, lights, buzzer, memory, Wi-Fi and fetching web pages,
// each given to the app (ui.c) through plat.h. Runs in the POOM's game slot like Lucky Little Lottery.
#include "plat.h"
#include "hw.h"
#include "ui.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

// ---------------------------------------------------------------- the basics
uint32_t p_ms(void){return (uint32_t)(esp_timer_get_time()/1000);}
uint8_t p_keys(void){return buttons();}   // the same bit order as K_U..K_B
void p_contrast(uint8_t c){oled_contrast(c);}
void p_leds(const uint8_t rgb[9][3]){leds_show(rgb);}
void p_tone(int hz,int ms){tone(hz,ms);}
uint32_t p_rand(void){return esp_random();}
void p_leave(void){tone(0,0);vTaskDelay(pdMS_TO_TICKS(50));esp_restart();}   // the POOM's bootloader goes back to its own menu after a game slot run

// the screen is slow (I2C), so it has its own task
static uint8_t s_front[1024];static SemaphoreHandle_t s_fmx;static TaskHandle_t s_disp;
static void disp_task(void *a){static uint8_t buf[1024];for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);xSemaphoreTake(s_fmx,portMAX_DELAY);memcpy(buf,s_front,1024);xSemaphoreGive(s_fmx);oled_flush(buf);}}
void p_show(const uint8_t fb[1024]){xSemaphoreTake(s_fmx,portMAX_DELAY);memcpy(s_front,fb,1024);xSemaphoreGive(s_fmx);xTaskNotifyGive(s_disp);}

// settings, in the POOM's memory
bool p_load(const char *key,void *d,size_t n){nvs_handle_t h;if(nvs_open("nimbus",NVS_READONLY,&h)!=ESP_OK)return false;size_t l=n;bool ok=nvs_get_blob(h,key,d,&l)==ESP_OK&&l==n;nvs_close(h);return ok;}
void p_save(const char *key,const void *d,size_t n){nvs_handle_t h;if(nvs_open("nimbus",NVS_READWRITE,&h)!=ESP_OK)return;
    void *old=malloc(n);size_t l=n;bool same=old&&nvs_get_blob(h,key,old,&l)==ESP_OK&&l==n&&!memcmp(old,d,n);free(old);   // unchanged: don't write, so the memory doesn't wear
    if(!same){nvs_set_blob(h,key,d,n);nvs_commit(h);}nvs_close(h);}

// ---------------------------------------------------------------- Wi-Fi (the joining and scanning run in their own task)
static EventGroupHandle_t s_ev;
#define EV_UP BIT0
#define EV_FAIL BIT1
static volatile int s_net=NET_IDLE,s_reason;static volatile bool s_want_up,s_scanning;
static void on_wifi(void *a,esp_event_base_t base,int32_t id,void *data){
    if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED){wifi_event_sta_disconnected_t *d=data;s_reason=d?d->reason:0;xEventGroupClearBits(s_ev,EV_UP);xEventGroupSetBits(s_ev,EV_FAIL);
        if(s_net==NET_UP)s_net=NET_FAILED;if(s_want_up&&!s_scanning)esp_wifi_connect();}
    else if(base==IP_EVENT&&id==IP_EVENT_STA_GOT_IP){xEventGroupClearBits(s_ev,EV_FAIL);xEventGroupSetBits(s_ev,EV_UP);s_net=NET_UP;}
}
typedef struct{int what;char ssid[33],pass[65];}net_job_t;   // what: 1 join, 2 scan
static QueueHandle_t s_netq;static ap_t s_aps[16];static volatile int s_naps=-1;
static int cmp_rssi(const void *a,const void *b){return ((ap_t*)b)->rssi-((ap_t*)a)->rssi;}
static void do_scan(void){
    s_scanning=true;s_want_up=false;esp_wifi_disconnect();s_net=NET_IDLE;
    wifi_scan_config_t sc={0};int n=0;
    if(esp_wifi_scan_start(&sc,true)==ESP_OK){uint16_t cnt=24;wifi_ap_record_t *r=calloc(cnt,sizeof *r);
        if(r&&esp_wifi_scan_get_ap_records(&cnt,r)==ESP_OK){
            for(int i=0;i<cnt&&n<16;i++){if(!r[i].ssid[0])continue;bool dup=false;for(int k=0;k<n;k++)if(!strcmp(s_aps[k].ssid,(char*)r[i].ssid)){dup=true;if(r[i].rssi>s_aps[k].rssi)s_aps[k].rssi=r[i].rssi;}
                if(dup)continue;snprintf(s_aps[n].ssid,33,"%s",(char*)r[i].ssid);s_aps[n].rssi=r[i].rssi;s_aps[n].open=r[i].authmode==WIFI_AUTH_OPEN;n++;}}
        free(r);}
    qsort(s_aps,n,sizeof *s_aps,cmp_rssi);s_scanning=false;s_naps=n;
}
static void do_join(const char *ssid,const char *pass){
    s_want_up=false;esp_wifi_disconnect();vTaskDelay(pdMS_TO_TICKS(100));s_net=NET_JOINING;s_reason=0;
    wifi_config_t c={0};memcpy(c.sta.ssid,ssid,strnlen(ssid,32));memcpy(c.sta.password,pass,strnlen(pass,64));
    c.sta.threshold.authmode=*pass?WIFI_AUTH_WPA_PSK:WIFI_AUTH_OPEN;c.sta.pmf_cfg.capable=true;c.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
    esp_wifi_set_config(WIFI_IF_STA,&c);xEventGroupClearBits(s_ev,EV_UP|EV_FAIL);s_want_up=true;esp_wifi_connect();
    int64_t end=esp_timer_get_time()+15000000LL;int tries=0;
    while(esp_timer_get_time()<end){EventBits_t b=xEventGroupWaitBits(s_ev,EV_UP|EV_FAIL,pdTRUE,pdFALSE,pdMS_TO_TICKS(500));
        if(b&EV_UP){xEventGroupSetBits(s_ev,EV_UP);s_net=NET_UP;return;}if((b&EV_FAIL)&&++tries>=4)break;}
    s_want_up=false;esp_wifi_disconnect();
    int r=s_reason;
    s_net=(r==WIFI_REASON_NO_AP_FOUND||r==WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY||r==WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD||r==WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD)?NET_NONET:
          (r==WIFI_REASON_AUTH_FAIL||r==WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT||r==WIFI_REASON_HANDSHAKE_TIMEOUT||r==WIFI_REASON_MIC_FAILURE||r==WIFI_REASON_CONNECTION_FAIL)?NET_NOPASS:NET_FAILED;
}
static void net_task(void *a){net_job_t j;for(;;){if(xQueueReceive(s_netq,&j,portMAX_DELAY)!=pdTRUE)continue;if(j.what==1)do_join(j.ssid,j.pass);else do_scan();memset(&j,0,sizeof j);}}
void p_join(const char *ssid,const char *pass){net_job_t j;memset(&j,0,sizeof j);j.what=1;snprintf(j.ssid,33,"%s",ssid);snprintf(j.pass,65,"%s",pass?pass:"");s_net=NET_JOINING;xQueueReset(s_netq);xQueueSend(s_netq,&j,0);memset(&j,0,sizeof j);}
int p_net(void){return s_net;}
int p_rssi(void){wifi_ap_record_t ap;if(s_net!=NET_UP||esp_wifi_sta_get_ap_info(&ap)!=ESP_OK)return 0;return ap.rssi;}
void p_scan(void){net_job_t j;memset(&j,0,sizeof j);j.what=2;s_naps=-1;xQueueReset(s_netq);xQueueSend(s_netq,&j,0);}
int p_scan_done(ap_t *o,int max){int n=s_naps;if(n<0)return -1;if(n>max)n=max;memcpy(o,s_aps,n*sizeof *o);return n;}
// the POOM keeps one saved network for all its apps: partition "poom_nvs", namespace "poom_sec" (as Lucky Little Lottery does)
static bool shared_open(nvs_handle_t *h,nvs_open_mode_t m){static bool init;if(!init){nvs_flash_init_partition("poom_nvs");init=true;}return nvs_open_from_partition("poom_nvs","poom_sec",m,h)==ESP_OK;}
bool p_shared_wifi(char ssid[33],char pass[65]){nvs_handle_t h;if(!shared_open(&h,NVS_READONLY))return false;size_t a=33,b=65;bool ok=nvs_get_str(h,"wifi_ssid",ssid,&a)==ESP_OK&&ssid[0];if(ok&&nvs_get_str(h,"wifi_pass",pass,&b)!=ESP_OK)pass[0]=0;nvs_close(h);return ok;}
void p_shared_wifi_set(const char *ssid,const char *pass){nvs_handle_t h;if(!shared_open(&h,NVS_READWRITE))return;nvs_set_str(h,"wifi_ssid",ssid);nvs_set_str(h,"wifi_pass",pass?pass:"");nvs_commit(h);nvs_close(h);}

// ---------------------------------------------------------------- web pages, fetched in their own task
#define BODY_MAX (32*1024)   // the forecast is about 6 KB
static char *s_body;static volatile int s_web=WEB_IDLE,s_code;static volatile int s_len;static char s_url[800];static TaskHandle_t s_webt;
// the real time: every web answer says when it was sent ("Date: Sat, 02 Jan 2027 17:44:22 GMT"), so the clock is right to the second
static volatile int64_t s_utc0;static volatile uint32_t s_utc_ms;
static int64_t days1970(int y,int m,int d){y-=m<=2;int64_t era=(y>=0?y:y-399)/400;int yoe=y-era*400;int doy=(153*(m+(m>2?-3:9))+2)/5+d-1;int doe=yoe*365+yoe/4-yoe/100+doy;return era*146097+doe-719468;}
static void read_date(const char *v){static const char *M="JanFebMarAprMayJunJulAugSepOctNovDec";char mon[4]={0};int d,y,h,mi,s;
    const char *c=strchr(v,',');if(!c)return;if(sscanf(c+1,"%d %3s %d %d:%d:%d",&d,mon,&y,&h,&mi,&s)!=6)return;const char *f=strstr(M,mon);if(!f||y<2025||y>2100)return;
    int m=(int)(f-M)/3+1;s_utc0=days1970(y,m,d)*86400+h*3600+mi*60+s;s_utc_ms=p_ms();}
int64_t p_utc(void){int64_t u=s_utc0;if(!u)return 0;return u+(int64_t)(uint32_t)(p_ms()-s_utc_ms)/1000;}
static esp_err_t on_http(esp_http_client_event_t *e){
    if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value&&!strcasecmp(e->header_key,"Date"))read_date(e->header_value);
    if(e->event_id==HTTP_EVENT_ON_DATA&&e->data_len>0){int n=e->data_len;if(s_len+n>BODY_MAX-1)n=BODY_MAX-1-s_len;if(n>0){memcpy(s_body+s_len,e->data,n);s_len+=n;s_body[s_len]=0;}}
    return ESP_OK;}
static volatile uint32_t s_want,s_doing;static SemaphoreHandle_t s_umx;   // only the newest request's answer is ever handed back
static void web_task(void *a){
    static char url[800];
    for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        while(s_doing!=s_want){
            xSemaphoreTake(s_umx,portMAX_DELAY);s_doing=s_want;memcpy(url,s_url,sizeof url);xSemaphoreGive(s_umx);
            s_len=0;s_body[0]=0;int code=0;
            esp_http_client_config_t c={.url=url,.event_handler=on_http,.timeout_ms=12000,.crt_bundle_attach=esp_crt_bundle_attach,.user_agent="NIMBUS/1.2 (+https://github.com/jaychugstein/NIMBUS)",.buffer_size=2048,.buffer_size_tx=1024};
            esp_http_client_handle_t h=esp_http_client_init(&c);bool ok=false;
            if(h){if(esp_http_client_perform(h)==ESP_OK){code=esp_http_client_get_status_code(h);ok=s_len>0;}esp_http_client_cleanup(h);}
            xSemaphoreTake(s_umx,portMAX_DELAY);if(s_doing==s_want){s_code=code;s_web=ok?WEB_OK:WEB_FAIL;}xSemaphoreGive(s_umx);   // a newer request came in meanwhile: go round again
        }
    }
}
void p_get(const char *url){xSemaphoreTake(s_umx,portMAX_DELAY);snprintf(s_url,sizeof s_url,"%s",url);s_want++;s_web=WEB_BUSY;xSemaphoreGive(s_umx);xTaskNotifyGive(s_webt);}
int p_got(const char **b,int *code){xSemaphoreTake(s_umx,portMAX_DELAY);int st=s_web;if(st==WEB_OK||st==WEB_FAIL){*b=s_body;*code=s_code;s_web=WEB_IDLE;}xSemaphoreGive(s_umx);return st;}

// ---------------------------------------------------------------- start
void app_main(void){
    esp_err_t e=nvs_flash_init();if(e==ESP_ERR_NVS_NO_FREE_PAGES||e==ESP_ERR_NVS_NEW_VERSION_FOUND){nvs_flash_erase();nvs_flash_init();}
    hw_init();
    s_fmx=xSemaphoreCreateMutex();xTaskCreate(disp_task,"disp",3072,NULL,3,&s_disp);
    s_body=malloc(BODY_MAX);s_body[0]=0;
    s_ev=xEventGroupCreate();esp_netif_init();esp_event_loop_create_default();esp_netif_create_default_wifi_sta();
    wifi_init_config_t wc=WIFI_INIT_CONFIG_DEFAULT();esp_wifi_init(&wc);esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,on_wifi,NULL);esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,on_wifi,NULL);
    esp_wifi_set_mode(WIFI_MODE_STA);esp_wifi_start();esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    s_netq=xQueueCreate(1,sizeof(net_job_t));xTaskCreate(net_task,"net",4096,NULL,4,NULL);
    s_umx=xSemaphoreCreateMutex();xTaskCreate(web_task,"web",8192,NULL,4,&s_webt);
    ui_start();
    TickType_t wake=xTaskGetTickCount();
    for(;;){ui_frame();buzzer_tick();vTaskDelayUntil(&wake,pdMS_TO_TICKS(33));}
}
