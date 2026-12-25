#ifndef COMMON_H
#define COMMON_H
#include <stdint.h>
#define LW 320
#define LH 180
#define SCALE 4
#define HW (LW*SCALE)
#define HH (LH*SCALE)
#define HORIZON 40          /* low-res sky line */
enum { W_SHALLOW, W_DEEP, W_FOAM, FLOAT_RED, FLOAT_WHITE, BED, ROCK, BANK, SKY, SPLASH, NCLASS };
extern const uint8_t PALETTE[NCLASS][3];   /* semantic-map colors */
void engine_draw(uint8_t map[LH][LW], int frame);
void enhance_init(void);
void enhance(const uint8_t map[LH][LW], uint8_t *rgb, int frame, unsigned layers);
#endif
