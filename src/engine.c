/* The "game": owns layout and motion, emits one class ID per pixel. No shading. */
#include "common.h"
const uint8_t PALETTE[NCLASS][3] = {
 {0x4A,0x9F,0xE0},{0x1A,0x4F,0x8A},{255,255,255},{0xE0,0x30,0x30},{0xF0,0xF0,0xF0},
 {0x8B,0x73,0x55},{0x6B,0x6B,0x6B},{0x5A,0x7A,0x3A},{0x87,0xCE,0xEB},{0xFF,0xFA,0xCD}};

static int disc(int x,int y,int cx,int cy,int rx,int ry){
    int dx=x-cx, dy=y-cy;
    return dx*dx*ry*ry + dy*dy*rx*rx <= rx*rx*ry*ry;
}
void engine_draw(uint8_t map[LH][LW], int frame){
    int p = frame % 48, tri = p<24 ? p : 48-p;   /* bob cycle */
    int fx=160, fy=108 + tri/4 - 3;
    for(int y=0;y<LH;y++) for(int x=0;x<LW;x++){
        int left = 70 - (y-HORIZON)/2, right = 250 + (y-HORIZON)/2;
        uint8_t c = y<HORIZON ? SKY : (x<left||x>right) ? BANK :
                    (x>left+40 && x<right-40) ? W_DEEP : W_SHALLOW;
        if(disc(x,y,95,130,13,8) || disc(x,y,230,80,9,5)) c=ROCK;
        if(y<=fy+6 && disc(x,y,fx,fy,16,18))
            c = (((y-fy+40)/6)&1) ? FLOAT_WHITE : FLOAT_RED;
        if(p>=22 && p<32)                        /* splash at bottom of bob */
            for(int i=-3;i<=3;i++){
                int t=p-22, sx=fx+i*(8+t), sy=fy+6 - t*(5-(i<0?-i:i)) + t*t/3;
                if(disc(x,y,sx,sy,1,1)) c=SPLASH;
            }
        map[y][x]=c;
    }
}
