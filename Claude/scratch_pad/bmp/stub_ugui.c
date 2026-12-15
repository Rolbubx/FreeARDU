#include <stdio.h>
#include "bitmaps/bmp.h"
// Test stub: records pixels into a canvas instead of a display
#define CW 320
#define CH 240
static uint32_t canvas[CH][CW];
void UG_DrawPixel(UG_S16 x, UG_S16 y, UG_COLOR c) { if (x>=0&&y>=0&&x<CW&&y<CH) canvas[y][x]=c; }
uint32_t canvas_at(int x,int y){ return canvas[y][x]; }
void canvas_clear(void){ for(int y=0;y<CH;y++) for(int x=0;x<CW;x++) canvas[y][x]=0xFFFFFFFFu; }
