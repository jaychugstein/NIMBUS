// NIMBUS: what the app needs from the POOM. main.c gives the real thing; the tests on a computer give stand-ins.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

enum { K_U=1, K_D=2, K_L=4, K_R=8, K_A=16, K_B=32 };   // A: the outer button (pick), B: the inner one (back)

uint32_t p_ms(void);                               // milliseconds since switch-on
int64_t  p_utc(void);                              // the real time (seconds since 1970, UTC) from the web's own clock, or 0 until it's known
uint8_t  p_keys(void);                             // buttons held now
void     p_show(const uint8_t fb[1024]);           // send the picture
void     p_contrast(uint8_t c);
void     p_leds(const uint8_t rgb[9][3]);          // 0-5: the 6 under the arrows, 6-8: the 3 by the buttons
void     p_tone(int hz, int ms);                   // 0 stops
uint32_t p_rand(void);
bool     p_load(const char *key, void *d, size_t n);
void     p_save(const char *key, const void *d, size_t n);
void     p_leave(void);                            // back to the POOM's menu

// Wi-Fi, all in the background: start one thing, then look at its state each frame
typedef struct { char ssid[33]; int rssi; bool open; } ap_t;
enum { NET_IDLE, NET_JOINING, NET_UP, NET_FAILED, NET_NOPASS, NET_NONET };
void p_join(const char *ssid, const char *pass);
int  p_net(void);
int  p_rssi(void);
void p_scan(void);
int  p_scan_done(ap_t *out, int max);              // -1 still looking, else how many
bool p_shared_wifi(char ssid[33], char pass[65]);  // the network saved in the POOM's own settings
void p_shared_wifi_set(const char *ssid, const char *pass);

// fetch a web page in the background
enum { WEB_IDLE, WEB_BUSY, WEB_OK, WEB_FAIL };
void p_get(const char *url);
int  p_got(const char **body, int *http_code);     // WEB_ value; body stays good until the next p_get
