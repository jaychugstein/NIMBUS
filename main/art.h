// NIMBUS: the pictures. Weather icons.
#pragma once
#include <stdint.h>
#include <stdbool.h>

void art_icon(int kind, bool day, int cx, int cy, int big, uint32_t t);   // big: 0 small (x -10..11, y -10..8), 1 large (x -15..15, y -14..11)



#define TITLE_MS 2400
void art_title(uint32_t t, bool press);   // press: the very first start, waiting for A
bool art_title_done(uint32_t t);
