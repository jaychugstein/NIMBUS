#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "plat.h"
extern uint32_t H_now;extern uint8_t H_keys;extern uint8_t H_fb[1024];extern uint8_t H_led[9][3];extern int H_contrast;extern bool H_left;extern FILE *H_snd;
extern char H_last_url[1024];extern int H_gets;extern int64_t H_utc0;extern uint32_t H_utc_ms;
typedef struct{int join_ms,result,pending,web_ms;bool drop;char good_pass[65];char saved_ssid[33],saved_pass[65];ap_t nets[16];int nnets;} H_net_t;
extern H_net_t HN;
void H_seed(uint32_t s);void H_wipe(void);
char *H_answer(const char *url,int *code);   // the test gives the web's answers (malloc'd, or NULL for no answer)
