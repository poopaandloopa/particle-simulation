CC = gcc
CFILES = main.c
CFLAGS = -Wall -Wextra -ggdb
LIBS = -lraylib -lm
LINK = -L/usr/local/lib

main: main.c shaders/particle_compute.glsl shaders/particle_vertex.glsl shaders/particle_fragment.glsl
	$(CC) $(CFLAGS) -o $@ $(CFILES) $(LIBS) $(LINK)
