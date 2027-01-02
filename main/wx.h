// NIMBUS: places, the weather, and reading the weather service's answers.
// Weather data by Open-Meteo.com (CC BY 4.0). Town search: Open-Meteo geocoding. AUTO: a guess from your internet address.
// Air quality: Open-Meteo, from CAMS (Copernicus). Warnings: Environment and Climate Change Canada, and the US National Weather Service.
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    char name[28];      // "Sudbury"
    char region[24];    // "Ontario"
    char cc[3];         // "CA"
    float lat, lon;
    uint8_t autoloc;    // 1: found by AUTO
} place_t;

// what the sky is doing, from the weather code
enum { K_CLEAR, K_MOSTLY, K_PARTLY, K_CLOUDY, K_FOG, K_DRIZZLE, K_FZDRIZZLE, K_RAIN, K_HEAVYRAIN, K_FZRAIN,
       K_SNOW, K_HEAVYSNOW, K_THUNDER, K_HAIL, K_N };

#define WX_H 24     // hours kept, from this hour on
#define WX_D 6      // days kept, today first
#define WX_Q 8      // 15 minute steps kept

typedef struct {
    bool ok;
    int utc_off;                 // seconds
    int y, mo, d, h, mi;         // local time the reading is for
    int dow;                     // 0 Sunday
    float temp, feels, wind, gust, precip;   // C, C, km/h, km/h, mm
    int wdir, hum, code, is_day;
    int nh; float htemp[WX_H]; int16_t hcode[WX_H]; int8_t hpop[WX_H], hday[WX_H]; int8_t h0;   // h0: hour of htemp[0]
    int nd; int16_t dcode[WX_D]; float dmax[WX_D], dmin[WX_D], uv[WX_D], dwind[WX_D]; int8_t dpop[WX_D], ddow[WX_D];
    int16_t rise[WX_D], set[WX_D];   // minutes after local midnight, -1 none (polar day or night)
    int8_t dmo[WX_D], dd[WX_D];
    int nq; int16_t q0; float qmm[WX_Q], qsnow[WX_Q];   // the next 2 hours in 15 minute steps: q0 is the first step's local minute of the day
} wx_t;

// air quality now
typedef struct { bool ok; int us; float aqhi; } aq_t;   // us: US AQI (-1 none); aqhi: Canada's AQHI worked out from the last 3 hours (-1 none)
int  wx_air_level(const aq_t *a, const char *cc, const char **word);   // the number to show, and its word ("GOOD", "LOW"); -1 none

// weather warnings in force
#define WX_NAL 3
#define WX_ALTXT 520
typedef struct { char name[40]; char colour;  // 'r' red, 'o' orange, 'y' yellow, 'g' grey
                 int32_t until;                // minutes since 2000 (UTC), 0 unknown
                 char text[WX_ALTXT]; } alert_t;
typedef struct { bool ok; int n; alert_t a[WX_NAL]; } alerts_t;
bool wx_alerts_here(const char *cc);                       // Canada and the US
void wx_url_alerts(char *out, const place_t *p);
bool wx_parse_alerts(const char *json, const char *cc, int32_t now_utc, alerts_t *out);
int32_t wx_utc_now(const wx_t *w, int minutes_later);       // minutes since 2000 (UTC), from the forecast's own clock
const char *wx_soon(const wx_t *w, int local_min, char *out);   // "Rain in 20 min", "Snow stops in 30 min", or NULL

int  wx_kind(int code);                  // K_ value
const char *wx_word(int code, bool day); // "LIGHT SNOW"
const char *wx_short(int code);          // up to 7 letters, for the 5 day page
bool wx_wet(int k);                      // rain, drizzle, snow, thunder...
bool wx_cold_kind(int k);                // snow and freezing kinds

// web addresses (out must hold WX_URL_MAX)
#define WX_URL_MAX 768
void wx_url_forecast(char *out, const place_t *p);
void wx_url_search(char *out, const char *typed);
void wx_url_air(char *out, const place_t *p);
extern const char *WX_AUTO_URL[3];

// read an answer: true if it made sense
bool wx_parse_forecast(const char *json, wx_t *w);
int  wx_parse_search(const char *json, place_t *out, int max);   // how many places
bool wx_parse_air(const char *json, aq_t *a);
bool wx_parse_auto(int which, const char *json, place_t *p);

// units
float wx_t_show(float c, bool f);        // C or F
float wx_w_show(float kmh, bool f);      // km/h or mph
int   wx_round(float v);
const char *wx_compass(int deg);         // "NW"
int   wx_dow(int y, int m, int d);       // 0 Sunday
extern const char *WX_DAY3[7];           // "SUN"
extern const char *WX_DAYLONG[7];        // "SUNDAY"
bool  wx_fahrenheit_country(const char *cc);
float wx_today_high(const wx_t *w);    // today's high, never below what it is right now
float wx_tonight_low(const wx_t *w);   // the coldest hour from now until 8 tomorrow morning
