#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "common.h"
static int save(const char *fmt,int n,const uint8_t *px,int w,int h){
    char name[64]; snprintf(name,sizeof name,fmt,n);
    FILE *f=fopen(name,"wb"); if(!f){perror(name);return 1;}
    fprintf(f,"P6\n%d %d\n255\n",w,h);
    int bad=fwrite(px,3,(size_t)w*h,f)!=(size_t)w*h;
    return fclose(f)||bad;
}
int main(int argc,char **argv){
    int frames=argc>1?atoi(argv[1]):48;
    unsigned layers=argc>2?(unsigned)strtoul(argv[2],0,0):127;
    static uint8_t map[LH][LW], sem[LH*LW*3], rgb[HW*HH*3];
    enhance_init();
    double total=0;
    for(int n=0;n<frames;n++){
        engine_draw(map,n);
        clock_t t=clock();
        enhance((const uint8_t(*)[LW])map,rgb,n,layers);
        total+=(double)(clock()-t)/CLOCKS_PER_SEC;
        for(int i=0;i<LH*LW;i++) for(int c=0;c<3;c++) sem[i*3+c]=PALETTE[map[i/LW][i%LW]][c];
        if(save("out/frame_%04d.ppm",n,rgb,HW,HH)||save("out/semantic_%04d.ppm",n,sem,LW,LH)) return 1;
    }
    if(frames>0) printf("%d frames, %.1f ms/frame enhance (one core)\n",frames,1000*total/frames);
    return 0;
}
