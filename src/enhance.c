/* Bleem-style enhancer: low-res class map in, high-res RGB out.
   Integer math and lookup tables only in the pixel loop. */
#include <math.h>
#include "common.h"
static int8_t  SINE[256];
static uint8_t CAUSTIC[256][256], PEBBLE[256][256];

static uint32_t hash(uint32_t a){ a*=2654435761u; a^=a>>15; a*=2246822519u; return a^(a>>13); }

/* tileable Worley (Voronoi F1) texture, 8x8 cells of 32px */
static void worley(uint8_t t[256][256], uint32_t seed, int caustic){
    for(int y=0;y<256;y++) for(int x=0;x<256;x++){
        int best=1<<30, id=0;
        for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){
            int cx=x/32+i, cy=y/32+j;
            uint32_t h=hash(((cx&7)*8+(cy&7))+seed);
            int dx=cx*32+(int)(h&31)-x, dy=cy*32+(int)((h>>8)&31)-y, d=dx*dx+dy*dy;
            if(d<best){best=d; id=(h>>16)&63;}
        }
        int d=(int)sqrt((double)best); if(d>31)d=31;
        if(caustic){ int v=d*d*d*d/3600; t[y][x]=v>120?120:v; }  /* sharpen ridges */
        else t[y][x]=id + 31-d;
    }
}
void enhance_init(void){
    for(int i=0;i<256;i++) SINE[i]=(int8_t)lrint(127*sin(i*6.283185307/256));
    worley(CAUSTIC,7,1); worley(PEBBLE,99,0);
}

static int clampi(int v,int lo,int hi){ return v<lo?lo:v>hi?hi:v; }
static int lerp(int a,int b,int t){ return a+(((b-a)*t)>>8); }
static void mix(int c[3],int r,int g,int b,int t){
    c[0]=lerp(c[0],r,t); c[1]=lerp(c[1],g,t); c[2]=lerp(c[2],b,t);
}
static int is_water(int k,unsigned L){
    return k==W_SHALLOW||k==W_DEEP||k==W_FOAM||(k==SPLASH&&!(L&64));
}
static uint8_t cls(const uint8_t m[LH][LW],int x,int y){
    return m[clampi(y,0,LH-1)][clampi(x,0,LW-1)];
}
static void solid(int k,int x,int y,int c[3]){
    static const uint8_t look[NCLASS][3]={
      {0},{0},{0},{200,38,34},{236,232,222},{139,115,85},{104,104,100},{78,112,50},{0},{245,250,255}};
    if(k==SKY){ int t=clampi(y*256/(HORIZON*SCALE),0,255);
        c[0]=lerp(92,196,t); c[1]=lerp(150,222,t); c[2]=lerp(214,238,t); return; }
    int n=(k==BANK||k==ROCK) ? (PEBBLE[(y/2)&255][(x/2)&255]-45)/2 : 0;
    for(int i=0;i<3;i++) c[i]=clampi(look[k][i]+n,0,255);
}

void enhance(const uint8_t m[LH][LW], uint8_t *rgb, int frame, unsigned L){
    static uint8_t foam[LH][LW];
    for(int y=0;y<LH;y++) for(int x=0;x<LW;x++){        /* foam mask, once per low-res cell */
        int near=0;
        if(is_water(m[y][x],L) && y>HORIZON+1)
            for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++)
                if(!is_water(cls(m,x+i,y+j),L)) near=255;
        foam[y][x]=near;
    }
    for(int Y=0;Y<HH;Y++) for(int X=0;X<HW;X++){
        /* bilinear footprint in the low-res map */
        int u=clampi(X*256/SCALE-128,0,(LW-1)*256), v=clampi(Y*256/SCALE-128,0,(LH-1)*256);
        int x0=u>>8, y0=v>>8, fx=u&255, fy=v&255;
        int cover=0, deep=0, fm=0, sw=0, acc[3]={0,0,0};
        for(int q=0;q<4;q++){
            int x=x0+(q&1), y=y0+(q>>1);
            int w=(((q&1)?fx:256-fx)*((q>>1)?fy:256-fy))>>8;
            int k=cls(m,x,y);
            if(is_water(k,L)){
                cover+=w; if(k==W_DEEP) deep+=w;
                fm+=w*foam[clampi(y,0,LH-1)][clampi(x,0,LW-1)];
            } else { int c[3]; solid(k,X,Y,c); sw+=w; for(int i=0;i<3;i++) acc[i]+=c[i]*w; }
        }
        int out[3]={0,0,0};
        if(sw) for(int i=0;i<3;i++) out[i]=acc[i]/sw;
        if(cover){
            /* two crossed wave trains give the ripple slope */
            int rx=(SINE[(X/2+frame*5)&255]+SINE[(Y+X/3-frame*3)&255])>>5;
            int ry=(SINE[(Y*2-frame*4)&255]+SINE[(X/3-Y/2+frame*7)&255])>>5;
            int depth=deep*255/cover;
            int c[3]={58,123,213};                                   /* 1 base */
            int bx=X+((L&8)?rx*2:0), by=Y+((L&8)?ry*2:0);            /* 4 refraction */
            if(L&2){                                                 /* 2 absorption */
                int p=PEBBLE[by&255][bx&255];
                c[0]=lerp(90+p,  14, 90+depth*150/255);
                c[1]=lerp(78+p,  72, 50+depth*150/255);
                c[2]=lerp(52+p/2,98, 40+depth*150/255);
            }
            if(L&16){                                                /* 5 caustics */
                int a=CAUSTIC[(by+frame*2)&255][(bx+frame)&255];
                int b=CAUSTIC[(by-frame)&255][(bx+97-frame*2)&255];
                int k=((a<b?a:b)*(300-depth))>>8;
                c[0]+=k; c[1]+=k; c[2]+=k*3/4;
            }
            if(L&4){                                                 /* 3 Fresnel */
                int g=clampi(256-(Y-HORIZON*SCALE)*256/(HH-HORIZON*SCALE),0,256);
                int g2=(g*g)>>8, f=14+((((g2*g2)>>8)*g*220)>>16);
                mix(c,170,208,235,f);
                int mk=cls(m,(X+rx*4)/SCALE, 2*114-(Y+ry*3)/SCALE);  /* float reflection */
                if((mk==FLOAT_RED||mk==FLOAT_WHITE) && Y/SCALE>=110){
                    int s[3]; solid(mk,X,Y,s); mix(c,s[0],s[1],s[2],90);
                }
            }
            if(L&32){                                                /* 6 specular */
                int s=(SINE[(X*3+Y+frame*9+ry*6)&255]+SINE[(Y*5-X+frame*6+rx*6)&255])-205;
                if(s>0){ c[0]+=s*5; c[1]+=s*5; c[2]+=s*4; }
            }
            if(L&64){                                                /* 7 foam */
                int f=fm/cover - 40 - PEBBLE[(Y*2+frame)&255][(X*2-frame*2)&255]*2;
                if(f>0) mix(c,240,247,250,clampi(f*2,0,230));
            }
            for(int i=0;i<3;i++) out[i]=lerp(out[i],clampi(c[i],0,255),cover>255?256:cover);
        }
        for(int i=0;i<3;i++) *rgb++=(uint8_t)out[i];
    }
}
