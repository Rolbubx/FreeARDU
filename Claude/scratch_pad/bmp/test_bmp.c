#include <stdio.h>
#include <string.h>
#include "bitmaps/bmp.h"
#include "bitmaps/sample.h"
uint32_t canvas_at(int x,int y); void canvas_clear(void);
static int fails=0;
#define CHECK(c) do{ if(!(c)){ printf("FAIL line %d: %s\n",__LINE__,#c); fails++; } else printf("ok   %s\n",#c);}while(0)
int main(void){
    bmp_info_t info;
    CHECK(bmp_info(sample_bmp, sample_bmp_len, &info) == BMP_OK);
    CHECK(info.width==64 && info.height==48 && info.bpp==24 && !info.top_down);
    CHECK(info.stride == 192);
    // sample: red top-left, green top-right, blue bottom-left, yellow bottom-right, white frame
    canvas_clear();
    CHECK(bmp_draw(10, 10, sample_bmp, sample_bmp_len) == BMP_OK);
    // image pixel (ix,iy) is drawn at screen (10+ix, 10+iy)
    CHECK(canvas_at(20,20)==0xDC2828u);    // red    (image 10,10)
    CHECK(canvas_at(60,20)==0x28C83Cu);    // green  (image 50,10)
    CHECK(canvas_at(20,50)==0x285AE6u);    // blue   (image 10,40)
    CHECK(canvas_at(60,50)==0xFAC81Eu);    // yellow (image 50,40)
    CHECK(canvas_at(10,10)==0xFFFFFFu);    // image corner is the white frame
    CHECK(canvas_at(9,9)==0xFFFFFFFFu);    // outside the image is untouched
    CHECK(canvas_at(10+63,10+47)==0xFFFFFFu);   // bottom-right corner is frame (white)
    // corrupt / bad inputs
    uint8_t bad[60]; memset(bad,0,sizeof bad);
    CHECK(bmp_info(bad, sizeof bad, &info) == BMP_ERR_FORMAT);
    CHECK(bmp_info(sample_bmp, 40, &info) == BMP_ERR_FORMAT);          // truncated
    CHECK(bmp_info(sample_bmp, sample_bmp_len - 100, &info) == BMP_ERR_FORMAT); // pixel data cut
    uint8_t c8[60]; memcpy(c8, sample_bmp, 54); c8[28]=8;                 // 8 bpp
    CHECK(bmp_info(c8, sizeof c8, &info) == BMP_ERR_UNSUPPORTED);
    // top-down, width 3 (row padding 3 bytes), 24 bpp: 3x2 image
    uint8_t td[54+12*2]; memset(td,0,sizeof td);
    memcpy(td,"BM",2); uint32_t sz=sizeof td; memcpy(td+2,&sz,4); uint32_t off=54; memcpy(td+10,&off,4);
    uint32_t dib=40; memcpy(td+14,&dib,4); int32_t w=3,h=-2; memcpy(td+18,&w,4); memcpy(td+22,&h,4);
    uint16_t pl=1,bpp=24; memcpy(td+26,&pl,2); memcpy(td+28,&bpp,2);
    // row 0 (top): red, green, blue (BGR) ; row 1: white x3
    uint8_t *p=td+54;
    p[0]=0,p[1]=0,p[2]=255; p[3]=0,p[4]=255,p[5]=0; p[6]=255,p[7]=0,p[8]=0; p[9]=0,p[10]=0; // + pad
    p[12]=255,p[13]=255,p[14]=255; p[15]=255,p[16]=255,p[17]=255; p[18]=255,p[19]=255,p[20]=255; p[21]=0,p[22]=0,p[23]=0;
    CHECK(bmp_info(td, sizeof td, &info) == BMP_OK);
    CHECK(info.top_down && info.stride==12);
    canvas_clear(); bmp_draw(0,0,td,sizeof td);
    CHECK(canvas_at(0,0)==0xFF0000u && canvas_at(1,0)==0x00FF00u && canvas_at(2,0)==0x0000FFu);
    CHECK(canvas_at(0,1)==0xFFFFFFu);
    printf("\n%s (%d failure%s)\n", fails?"FAILED":"ALL PASSED", fails, fails==1?"":"s");
    return fails!=0;
}
