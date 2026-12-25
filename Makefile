CC ?= cc
CFLAGS ?= -O3 -std=c99 -Wall -Wextra

bleem-water: src/*.c src/common.h
	$(CC) $(CFLAGS) src/*.c -o $@ -lm

run: bleem-water
	mkdir -p out && ./bleem-water

video: run
	ffmpeg -y -framerate 24 -i out/frame_%04d.ppm -pix_fmt yuv420p water.mp4

clean:
	rm -rf bleem-water out water.mp4
